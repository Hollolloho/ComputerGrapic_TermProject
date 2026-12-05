#include "combat_encounter.h"
#include "drone/drone_behavior.h"
#include <algorithm>
#include <cmath>

namespace aegis::combat
{

void CombatEncounter::ResetCombat()
{
    inventory.Reset();
    powerOn.Clear();
    playerFlights.clear();
    enemyFlights.clear();
    impactShards.clear();
    droneLockOns.clear();
    droneShots.clear();
    bossShots.clear();
    turretShots.clear();
    impacts.clear();
    fadingTrails.clear();
    trailMotes.clear();
    result = EncounterResult::Running;
    health = 100;
    playerShots = enemyShots = 0;
    damageFlash = playerCooldown = 0;
}

bool CombatEncounter::UpdateDroneAndTrackLockOn(DroneBehavior& drone, float gameDeltaTime,
                                              const glm::vec3& eye, const std::vector<Collider>& walls)
{
    const DronePhase before = drone.Phase();
    const bool fired = drone.Update(gameDeltaTime, eye, walls);
    // 조준 레이저가 처음 켜지는 프레임에만 드론의 총구 위치를 기록한다.
    if (before != DronePhase::Warning && drone.Phase() == DronePhase::Warning)
        droneLockOns.push_back(drone.Muzzle());
    return fired;
}

bool CombatEncounter::DamagePlayer(int amount)
{
    if (cheat)
        return false;
    health = std::max(0, health - amount);
    damageFlash = 0.3f;
    return true;
}

void CombatEncounter::RecoverAfterClear()
{
    // 현재 체력의 25%를 올림해 회복한다.
    health = std::min(100, health + (health + 3) / 4);
}

void CombatEncounter::CarryPlayer(int previousHealth, const WeaponInventory& previousInventory)
{
    health = previousHealth;
    inventory = previousInventory;
    // 매 구역은 꽉 찬 권총 한 자루로 시작한다(바로가기·재시작은 ResetCombat에서 새 권총을 받는다).
    inventory.Refill();
}

void CombatEncounter::PlacePistol(const glm::vec3& position)
{
    inventory.SpawnDrop(position);
}

void CombatEncounter::DropCarriedPistol(EnemySlot slot, int index, const glm::vec3& position)
{
    // 무작위 드롭 대신 구역 설정에서 지정한 적만 권총을 떨어뜨려 구역마다 탄 수가 정해진다.
    const float FloorHeight = 0.12f;
    for (const PistolCarrier& carrier : pistolCarriers)
    {
        if (carrier.slot == slot && carrier.index == index)
        {
            PlacePistol({position.x, FloorHeight, position.z});
            return;
        }
    }
}

void CombatEncounter::UpdateShotCooldown(float realDeltaTime)
{
    playerCooldown = std::max(0.0f, playerCooldown - realDeltaTime);
    // float 계산에서 남는 미세한 오차로 발사가 한 프레임 늦어지지 않게 한다.
    if (playerCooldown < 0.000001f)
        playerCooldown = 0;
}

void CombatEncounter::UpdateBulletEffects(float gameDeltaTime)
{
    if (gameDeltaTime <= 0)
        return;
    UpdateShards(impactShards, gameDeltaTime);

    std::size_t trailsKept = 0;
    for (auto& trail : fadingTrails)
    {
        trail.age += gameDeltaTime;
        if (trail.age < TrailLifetime)
            fadingTrails[trailsKept++] = trail;
    }
    fadingTrails.resize(trailsKept);

    std::size_t motesKept = 0;
    for (auto& mote : trailMotes)
    {
        mote.age += gameDeltaTime;
        if (mote.age < TrailMoteLifetime)
            trailMotes[motesKept++] = mote;
    }
    trailMotes.resize(motesKept);
}

bool CombatEncounter::AdvanceFlight(Flight& flight, float gameDeltaTime,
                                    const std::vector<Collider>& walls, Hit& hit, const Hit* modelHit)
{
    if (!flight.bullet.active)
        return false;
    const auto start = flight.bullet.position;
    const bool collided = AdvanceBullet(flight.bullet, gameDeltaTime, walls, hit, modelHit);
    const float travelTime = collided ? gameDeltaTime * hit.fraction : gameDeltaTime;
    RecordFlightTravel(flight, start, gameDeltaTime, travelTime);
    return collided;
}

void CombatEncounter::RecordFlightTravel(Flight& flight, const glm::vec3& start,
                                         float gameDeltaTime, float travelTime)
{
    const auto& bullet = flight.bullet;
    const glm::vec3 delta = bullet.position - start;
    const float distance = glm::length(delta);
    if (std::isfinite(distance) && distance > 0 && travelTime > 0)
    {
        const glm::vec3 axis = delta / distance;
        const glm::vec3 up = std::abs(axis.y) < 0.95f ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
        const glm::vec3 right = glm::normalize(glm::cross(axis, up));
        const glm::vec3 across = glm::cross(right, axis);
        const glm::vec3 scatter[] = {right, -right, across, -across};

        // 지난 프레임에서 남은 거리부터 이번 이동 구간의 입자 간격을 채운다.
        double offset = flight.distanceToMote;
        while (offset <= distance)
        {
            const float fraction = static_cast<float>(offset / distance);
            const float age = gameDeltaTime - travelTime * fraction;
            if (age < TrailMoteLifetime)
            {
                const auto step = scatter[flight.moteIndex % 4] * 0.036f;
                trailMotes.push_back({PointOnSegment(start, bullet.position, fraction) + step, age, flight.bulletStyle});
            }
            ++flight.moteIndex;
            offset += TrailMoteSpacing;
        }
        flight.distanceToMote = offset - distance;
    }

    const float duration = flight.age + travelTime;
    const float endAge = gameDeltaTime - travelTime;
    flight.age += gameDeltaTime;
    // 충돌하거나 수명이 끝난 탄의 마지막 잔상도 이후 프레임에서 옅어진다.
    if ((!bullet.active || flight.age >= BulletLifetime) && duration > 0 && endAge < TrailLifetime)
        fadingTrails.push_back({bullet.position, bullet.velocity, duration, endAge, flight.bulletStyle});
}

void CombatEncounter::ShatterBullet(const Bullet& bullet, bool enemy)
{
    impacts.push_back(bullet.position);
    // 충돌한 지점에서 탄이 날아온 쪽으로 여섯 조각이 퍼진다.
    glm::vec3 back(0, 0, 1);
    const float speed = glm::length(bullet.velocity);
    if (std::isfinite(speed) && speed > 0)
        back = -bullet.velocity / speed;
    glm::vec3 up(0, 1, 0);
    if (std::abs(back.y) > 0.95f)
        up = glm::vec3(1, 0, 0);
    const glm::vec3 right = glm::normalize(glm::cross(up, back));
    up = glm::cross(back, right);

    const int pieceCount = 6;
    const glm::vec3 scatter[pieceCount] = {
        {-0.9f, 0.6f, 0.8f}, {0.7f, 0.8f, 1.1f}, {-0.4f, -0.8f, 0.9f},
        {0.9f, -0.5f, 0.7f}, {0.1f, 1.2f, 0.6f}, {-1.1f, -0.2f, 1.0f}
    };
    for (int i = 0; i < pieceCount; ++i)
    {
        const glm::vec3& piece = scatter[i];
        const glm::vec3 velocity = piece.x * right + piece.y * up + piece.z * back;
        impactShards.push_back({bullet.position, velocity, 0, 0.36f + 0.025f * i,
                                0.022f + 0.005f * (i % 3), enemy});
    }
}

bool CombatEncounter::FindShotHit(const glm::vec3& start, const glm::vec3& end, Hit& hit) const
{
    std::vector<Collider> storage;
    const bool hitCollider = FindFirstHit(start, end, InteractionColliders(storage), hit);
    Hit modelHit;
    if (FindShotModelHit(start, end, modelHit) && (!hitCollider || modelHit.fraction < hit.fraction))
    {
        hit = modelHit;
        return true;
    }
    return hitCollider;
}

bool CombatEncounter::CanFire() const
{
    return result == EncounterResult::Running &&
           inventory.Rounds() > 0 &&
           playerCooldown <= 0 &&
           playerFlights.size() < 64;
}

bool CombatEncounter::Fire(const glm::vec3& origin, const glm::vec3& direction)
{
    if (!CanFire())
    {
        return false;
    }
    Bullet shot;
    if (!MakeBullet(origin, direction, PlayerBulletSpeed, inventory.EquippedId(), shot))
    {
        return false;
    }
    playerFlights.push_back({shot, 0});
    if (!cheat)
        inventory.SpendRound();
    playerCooldown = 0.25f;
    ++playerShots;
    return true;
}

bool CombatEncounter::DropWeapon(const glm::vec3& eye, const glm::vec3& direction)
{
    std::vector<Collider> storage;
    return result != EncounterResult::Failed && inventory.Drop(eye, direction, InteractionColliders(storage));
}

bool CombatEncounter::Interact(const glm::vec3& eye, const glm::vec3& direction)
{
    std::vector<Collider> storage;
    return result != EncounterResult::Failed &&
           inventory.Interact(eye, direction, InteractionColliders(storage));
}

WeaponInteraction CombatEncounter::InteractionHint(const glm::vec3& eye, const glm::vec3& direction) const
{
    std::vector<Collider> storage;
    return result == EncounterResult::Failed ? WeaponInteraction::None
                                             : inventory.Hint(eye, direction, InteractionColliders(storage));
}

} // namespace aegis::combat
