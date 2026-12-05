// 제자리 포탑의 조준 경고와 사격 간격을 세계 시간으로 갱신한다.
#include "fixed_turret.h"
#include "main/GameMath.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/trigonometric.hpp>
#include <algorithm>
#include <cmath>

namespace aegis::combat
{
namespace
{
const float pivotHeight = 1.62f;
const float barrelReach = 1.115f;
const float twinBarrelOffset = 0.57f;

Collider TurnedBox(ObjectId id, HitKind kind, const glm::mat4& transform,
                   const glm::vec3& low, const glm::vec3& high, bool enabled)
{
    const glm::vec3 halfSize = (high - low) * .5f;
    const glm::vec3 right(transform[0]), up(transform[1]), forward(transform[2]);
    const auto center = glm::vec3(transform * glm::vec4((low + high) * .5f, 1));
    const auto extent = glm::abs(right) * halfSize.x + glm::abs(up) * halfSize.y +
                        glm::abs(forward) * halfSize.z;
    return {id, kind, center - extent, center + extent, enabled, halfSize, right, up};
}

// HeadTransform·BarrelTransform과 같은 규칙: 좌우는 atan2(x, z), 상하는 asin(y).
glm::vec3 AimDirection(float yaw, float pitch)
{
    return {std::cos(pitch) * std::sin(yaw), std::sin(pitch), std::cos(pitch) * std::cos(yaw)};
}

// 임계 감쇠 스프링으로 current를 target에 다가가게 한다(처음 빠르고, 넘치지 않고 멈춤).
// velocity는 프레임 사이에 유지되는 회전 속도이고, 한 프레임 회전은 maxSpeed * dt를 넘지 않는다.
float DampAngle(float current, float target, float& velocity, float turnTime, float maxSpeed, float dt)
{
    const float omega = 2.f / std::max(turnTime, 1e-4f);
    const float x = omega * dt;
    const float decay = 1.f / (1.f + x + .48f * x * x + .235f * x * x * x);
    const float error = current - target;
    const float temp = (velocity + omega * error) * dt;
    velocity = (velocity - omega * temp) * decay;
    float next = target + (error + temp) * decay;
    // 목표를 넘어가면 목표에서 멈춘다.
    if ((target - current > 0.f) == (next > target))
    {
        next = target;
        velocity = 0.f;
    }
    const float step = std::clamp(next - current, -maxSpeed * dt, maxSpeed * dt);
    velocity = std::clamp(velocity, -maxSpeed, maxSpeed);
    return current + step;
}

// 남은 각도가 lock 안이면 목표에 딱 맞추고 멈춰 떨림을 없앤다.
float LockAngle(float current, float target, float& velocity, float lock)
{
    if (std::abs(target - current) > lock)
        return current;
    velocity = 0.f;
    return target;
}

// 좌우 각도 차이를 -π~π로 감아 짧은 쪽으로 돌게 한다.
float WrapAngle(float angle)
{
    return std::remainder(angle, glm::radians(360.f));
}
} // namespace

glm::vec3 FixedTurret::Pivot() const
{
    return position + glm::vec3(0, pivotHeight, 0);
}

void FixedTurret::TurnToward(const glm::vec3& target, float gameDeltaTime)
{
    const glm::vec3 toTarget = target - Pivot();
    if (glm::dot(toTarget, toTarget) < 1e-8f)
        return;
    const glm::vec3 targetDirection = glm::normalize(toTarget);
    const float targetRotY = std::atan2(targetDirection.x, targetDirection.z);
    const float height = std::clamp(targetDirection.y, -1.f, 1.f);
    const float minRotX = glm::radians(TurretAim.pitchMin);
    const float maxRotX = glm::radians(TurretAim.pitchMax);
    const float targetRotX = std::clamp(std::asin(height), minRotX, maxRotX);

    // Y축은 현재 각도에서 목표까지 짧은 방향으로 돌린다.
    const float nearRotY = yaw + WrapAngle(targetRotY - yaw);
    const float lockAngle = glm::radians(TurretAim.lockAngle);
    const float rotYSpeed = glm::radians(TurretAim.yawSpeed);
    const float rotXSpeed = glm::radians(TurretAim.pitchSpeed);
    const float nextRotY = DampAngle(yaw, nearRotY, yawVelocity, TurretAim.turnTime, rotYSpeed, gameDeltaTime);
    const float lockedRotY = LockAngle(nextRotY, nearRotY, yawVelocity, lockAngle);
    const float nextRotX = DampAngle(pitch, targetRotX, pitchVelocity, TurretAim.turnTime, rotXSpeed, gameDeltaTime);
    pitch = LockAngle(nextRotX, targetRotX, pitchVelocity, lockAngle);
    yaw = WrapAngle(lockedRotY);
    direction = AimDirection(yaw, pitch);
}

bool FixedTurret::AimedAt(const glm::vec3& target) const
{
    const auto delta = target - Pivot();
    if (glm::dot(delta, delta) < 1e-8f)
        return true;
    const float cosine = glm::dot(direction, glm::normalize(delta));
    return cosine >= std::cos(glm::radians(TurretAim.fireTolerance));
}

bool FixedTurret::SetPosition(const glm::vec3& point)
{
    if (!IsFinite(point))
    {
        return false;
    }
    position = point;
    Reset();
    return true;
}

void FixedTurret::Configure(TurretType model, const glm::vec3& point, ObjectId index,
                           float rotYDegrees, float initialDelay)
{
    type = model;
    number = index;
    spawnRotY = glm::radians(rotYDegrees);
    firstAimDelay = initialDelay;
    SetPosition(point);
}

void FixedTurret::Reset()
{
    timer = firstAimDelay;
    phase = timer > 0 ? TurretPhase::Cooldown : TurretPhase::Idle;
    // 생성·재시작할 때는 배치 방향을 바로 잡아 엉뚱한 쪽에서 돌아오지 않게 한다.
    yaw = WrapAngle(spawnRotY);
    pitch = 0;
    yawVelocity = pitchVelocity = 0;
    direction = AimDirection(yaw, pitch);
    firingBarrel = 0;
    shotAge.fill(1e3f);
    destroyedArmed = false;
    aimPoint = Pivot() + direction * 5.0f;
}

void FixedTurret::Disarm()
{
    if (Alive())
    {
        phase = TurretPhase::Disarmed;
        timer = 0;
    }
}

void FixedTurret::Destroy()
{
    if (!Alive())
        return;
    destroyedArmed = Armed();
    phase = TurretPhase::Destroyed;
    timer = 0;
}

float FixedTurret::BarrelOffset(int barrel) const
{
    if (type == TurretType::SingleC) return 0;
    return barrel == 0 ? -twinBarrelOffset : twinBarrelOffset;
}

glm::vec3 FixedTurret::Muzzle() const
{
    return Muzzle(firingBarrel);
}

glm::vec3 FixedTurret::Muzzle(int barrel) const
{
    return glm::vec3(BarrelTransform() * glm::vec4(BarrelOffset(barrel), 0, barrelReach, 1));
}

glm::mat4 FixedTurret::HeadTransform() const
{
    const float rotY = std::atan2(direction.x, direction.z);
    return glm::rotate(glm::translate(glm::mat4(1), position), rotY, glm::vec3(0, 1, 0));
}

glm::mat4 FixedTurret::BarrelTransform() const
{
    const float rotX = -std::asin(std::clamp(direction.y, -1.0f, 1.0f));
    const auto pivot = glm::translate(HeadTransform(), {0, pivotHeight, 0});
    return glm::rotate(pivot, rotX, glm::vec3(1, 0, 0));
}

Collider FixedTurret::Body() const
{
    const float halfWidth = type == TurretType::Twin ? 0.925f : 0.81f;
    const float height = type == TurretType::Twin ? 2.118f : 2.18f;
    return {BodyTarget(), HitKind::Body, position + glm::vec3(-halfWidth, 0, -halfWidth),
            position + glm::vec3(halfWidth, height, halfWidth), Alive()};
}

Collider FixedTurret::Weapon(int barrel) const
{
    // 두 OBJ에서 돌출된 포신은 피벗 기준 Z 0.605~1.115, 반 폭과 높이 약 0.20이다.
    const float x = BarrelOffset(barrel);
    return TurnedBox(WeaponTarget(), HitKind::Weapon, BarrelTransform(),
                     {x - .202f, -.202f, .605f}, {x + .202f, .202f, barrelReach},
                     Armed() && (barrel == 0 || type == TurretType::Twin));
}

std::array<Collider, FixedTurret::TargetCount> FixedTurret::Targets() const
{
    // 받침은 제자리에 있고 머리는 Y 회전, Single_C의 노출 몸체는 포신과 함께 X 회전한다.
    auto base = Body();
    base.minimum.z = position.z - .82f;
    base.maximum.z = position.z + .82f;
    base.maximum.y = position.y + .86f;
    const bool twin = type == TurretType::Twin;
    const auto head = TurnedBox(BodyTarget(), HitKind::Body, HeadTransform(),
                               twin ? glm::vec3(-1.025f, .82f, -.725f) : glm::vec3(-.77f, .82f, -.69f),
                               twin ? glm::vec3(1.025f, 2.118f, .78f) : glm::vec3(.77f, 2.18f, .605f),
                               Alive());
    const auto core = TurnedBox(BodyTarget(), HitKind::Body, BarrelTransform(),
                               {-.395f, -.38f, -.53f}, {.395f, .38f, .45f}, Alive() && !twin);
    return {base, head, core, Weapon(), Weapon(1)};
}

bool FixedTurret::Update(float gameDeltaTime, const glm::vec3& eye, const std::vector<Collider>& walls)
{
    if (!std::isfinite(gameDeltaTime) || gameDeltaTime <= 0)
    {
        return false;
    }
    // 무력화된 뒤에도 달아오른 포신은 계속 식는다.
    for (auto& age : shotAge)
        age += gameDeltaTime;
    if (!Armed() || !IsFinite(eye))
    {
        return false;
    }
    if (phase == TurretPhase::Firing)
    {
        TurnToward(aimPoint, gameDeltaTime);
        timer -= gameDeltaTime;
        if (timer > 0)
            return false;

        // 첫 탄의 조준점을 유지한 채 오른쪽 포신에서 이어 쏜다.
        firingBarrel = 1;
        phase = TurretPhase::Cooldown;
        timer = TurretAim.cooldownSeconds;
        return Fire(walls);
    }
    const bool visible = glm::length(eye - position) < TurretAim.detectRange &&
        (!IsBlocked(Muzzle(0), eye, walls) ||
         (type == TurretType::Twin && !IsBlocked(Muzzle(1), eye, walls)));
    if (phase == TurretPhase::Cooldown)
    {
        // 식는 동안에도 보이는 플레이어를 따라 돌아 다음 조준을 준비한다.
        if (visible)
            TurnToward(eye, gameDeltaTime);
        timer -= gameDeltaTime;
        if (timer <= 0)
        {
            phase = TurretPhase::Idle;
        }
        return false;
    }
    if (!visible)
    {
        phase = TurretPhase::Idle;
        timer = 0;
        return false;
    }
    if (phase == TurretPhase::Idle)
    {
        const auto delta = eye - (position + glm::vec3(0, pivotHeight, 0));
        if (glm::dot(delta, delta) < 1e-8f)
        {
            return false;
        }
        // 조준점만 고정하고, 머리·포신은 경고 시간 동안 그쪽으로 돌아간다.
        aimPoint = eye;
        firingBarrel = 0;
        phase = TurretPhase::Warning;
        timer = TurretAim.warningSeconds;
        TurnToward(aimPoint, gameDeltaTime);
        return false;
    }
    TurnToward(aimPoint, gameDeltaTime);
    timer -= gameDeltaTime;
    // 경고 시간이 끝나도 포신이 조준점을 향할 때까지는 쏘지 않는다.
    if (timer > 0 || !AimedAt(aimPoint))
    {
        return false;
    }
    if (type == TurretType::Twin)
    {
        phase = TurretPhase::Firing;
        timer = TurretAim.twinShotInterval;
    }
    else
    {
        phase = TurretPhase::Cooldown;
        timer = TurretAim.cooldownSeconds;
    }
    return Fire(walls);
}

bool FixedTurret::Fire(const std::vector<Collider>& walls)
{
    // 탄은 순간 목표 방향이 아니라 지금 포신이 향한 선 위, 고정 조준점과 같은 거리로 간다.
    aimPoint = Pivot() + direction * glm::length(aimPoint - Pivot());
    if (IsBlocked(Muzzle(), aimPoint, walls))
        return false;
    shotAge[firingBarrel] = 0;
    return true;
}
} // namespace aegis::combat
