#pragma once

#include "combat.h"
#include "enemy_power_on.h"
#include "gameplay/effects/destruction_effects.h"
#include "gameplay/weapons/weapon_inventory.h"
#include <utility>

namespace aegis::combat
{
class DroneBehavior;

enum class EncounterResult
{
    Running,
    Securing,
    Failed,
    Cleared
};

// 드론이 실제로 한 발 쏜 순간. 화면 연출이 프레임마다 한 번 가져가고 비운다.
struct DroneShot
{
    glm::vec3 origin;
    glm::vec3 direction;
};

// 권총을 지닌 적을 가리킨다. index는 같은 종류 안에서 배치한 순서다.
enum class EnemySlot
{
    PatrolDrone, // 구역 기본 순찰 드론(index 0)
    ExtraDrone,
    Turret,
    CoreDrone, // 코어실 호위 드론
    CoreTurret // 코어실 호위 포탑
};

struct PistolCarrier
{
    EnemySlot slot;
    int index;
};

class CombatEncounter
{
public:
    virtual ~CombatEncounter() = default;
    virtual void Update(float realDeltaTime, float gameDeltaTime, const glm::vec3& eye,
                        const glm::vec3& forward) = 0;

    bool CanFire() const;
    bool Fire(const glm::vec3& origin, const glm::vec3& direction);
    bool FindShotHit(const glm::vec3& start, const glm::vec3& end, Hit& hit) const;
    bool DropWeapon(const glm::vec3& eye, const glm::vec3& direction);
    bool Interact(const glm::vec3& eye, const glm::vec3& direction);
    WeaponInteraction InteractionHint(const glm::vec3& eye, const glm::vec3& direction) const;

    EncounterResult Result() const { return result; }
    int Health() const { return health; }
    // 치트: 켜면 플레이어가 피해를 받지 않고, 탄을 쓰지 않으며, 들고 있는 총도 부서지지 않는다.
    void SetCheat(bool enabled) { cheat = enabled; }
    std::vector<glm::vec3> TakeDroneLockOns() { return std::exchange(droneLockOns, {}); }
    std::vector<DroneShot> TakeDroneShots() { return std::exchange(droneShots, {}); }
    // 보스가 발사한 순간. 드론 기록과 같은 모양(발사 위치·방향)으로 프레임마다 가져가고 비운다.
    std::vector<DroneShot> TakeBossShots() { return std::exchange(bossShots, {}); }
    // 포탑이 발사한 순간(소리용). 드론 기록과 같은 모양으로 가져가고 비운다.
    std::vector<DroneShot> TakeTurretShots() { return std::exchange(turretShots, {}); }
    // 탄이 무언가에 부딪혀 부서진 위치(소리용).
    std::vector<glm::vec3> TakeImpacts() { return std::exchange(impacts, {}); }
    // 방금 켜지기 시작한 적의 위치(소리용).
    std::vector<glm::vec3> TakePoweredOn() { return powerOn.TakeStarted(); }
    void RecoverAfterClear();
    void CarryPlayer(int previousHealth, const WeaponInventory& previousInventory);
    void PlacePistol(const glm::vec3& position);
    // 쓰러질 때 권총을 떨어뜨리는 적. 리셋해도 유지되고 구역을 불러올 때 바뀐다.
    void SetPistolCarriers(const std::vector<PistolCarrier>& carriers) { pistolCarriers = carriers; }
    // 문을 넘어 들어온 구역의 적을 가까운 순서로 하나씩 켠다. 리셋하면 모두 켜진 상태로 돌아간다.
    virtual void StartPowerOn(const glm::vec3&) {}
    // 다음 방 미리보기: 모두 꺼진 채로 그린다.
    void HoldDormant() { powerOn.HoldDormant(); }
    const EnemyPowerOn& PowerOn() const { return powerOn; }
    int PlayerShots() const { return playerShots; }
    int EnemyShots() const { return enemyShots; }
    float DamageFlash() const { return damageFlash; }
    const WeaponInventory& Inventory() const { return inventory; }
    const std::vector<Flight>& PlayerFlights() const { return playerFlights; }
    const std::vector<Flight>& EnemyFlights() const { return enemyFlights; }
    const std::vector<CrystalShard>& ImpactShards() const { return impactShards; }
    const std::vector<CrystalTrail>& FadingTrails() const { return fadingTrails; }
    const std::vector<CrystalMote>& TrailMotes() const { return trailMotes; }

protected:
    virtual bool FindShotModelHit(const glm::vec3&, const glm::vec3&, Hit&) const { return false; }
    void ResetCombat();
    // 쓰러진 적이 권총을 지닌 적이면 그 자리 바닥에 권총을 떨어뜨린다.
    void DropCarriedPistol(EnemySlot slot, int index, const glm::vec3& position);
    void UpdateShotCooldown(float realDeltaTime);
    void UpdateBulletEffects(float gameDeltaTime);
    bool UpdateDroneAndTrackLockOn(DroneBehavior& drone, float gameDeltaTime,
                                  const glm::vec3& eye, const std::vector<Collider>& walls);
    bool AdvanceFlight(Flight& flight, float gameDeltaTime, const std::vector<Collider>& walls,
                       Hit& hit, const Hit* modelHit = nullptr);
    void RecordFlightTravel(Flight& flight, const glm::vec3& start, float gameDeltaTime, float travelTime);
    void ShatterBullet(const Bullet& bullet, bool enemy);
    // 플레이어 피해를 한곳에서 처리한다. 치트 중이면 피해 없이 false를 돌려준다.
    bool DamagePlayer(int amount);

    WeaponInventory inventory;
    EnemyPowerOn powerOn;
    std::vector<Flight> playerFlights, enemyFlights;
    std::vector<CrystalShard> impactShards;
    std::vector<DroneShot> droneShots;
    std::vector<DroneShot> bossShots;
    std::vector<DroneShot> turretShots;
    std::vector<glm::vec3> impacts;
    EncounterResult result{EncounterResult::Running};
    int health{100};
    int enemyShots{};
    float damageFlash{};
    bool cheat{};

private:
    // 매 프레임 충돌체를 만드는 전투에서만 storage를 채운다.
    virtual const std::vector<Collider>& InteractionColliders(std::vector<Collider>& storage) const = 0;

    float playerCooldown{};
    int playerShots{};
    std::vector<glm::vec3> droneLockOns;
    std::vector<PistolCarrier> pistolCarriers;
    std::vector<CrystalTrail> fadingTrails;
    std::vector<CrystalMote> trailMotes;
};

} // namespace aegis::combat
