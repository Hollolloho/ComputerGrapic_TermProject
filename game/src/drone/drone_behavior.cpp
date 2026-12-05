// 드론의 순찰 → 조준 경고 → 사격 → 대기와 무장 해제·파괴 상태를 관리한다.
#include "drone_behavior.h"
#include "main/GameMath.h"
#include "gameplay/player/player_settings.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/trigonometric.hpp>
#include <glm/vec2.hpp>

namespace aegis::combat
{
namespace
{
const double WarningDuration = 2.0;
const double AimLockDuration = 0.2;
// 조립 모델의 asset/drone/obj/assembly.json에 있는 부품 원점이다.
const glm::vec3 SensorPivot(0.f, -.015f, .49f);
const glm::vec3 WeaponPivot(0.f, -.35f, .13f);
const glm::vec3 LensCenter(0.f, -.015f, .635f);
const glm::vec3 MuzzleCenter(0.f, -.43f, .68f);
}

float DroneBehavior::WarningElapsed() const
{
    return phase == DronePhase::Warning ? static_cast<float>(WarningDuration - timer) : 0.f;
}

float DroneBehavior::WarningProgress() const
{
    return std::clamp(WarningElapsed() / static_cast<float>(WarningDuration), 0.f, 1.f);
}

bool DroneBehavior::SetSpawn(const glm::vec3& point, float rotYRadians, float endZ)
{
    if (!IsFinite(point) || !std::isfinite(rotYRadians) || !std::isfinite(endZ))
    {
        return false;
    }
    spawn = point;
    spawnRotY = rotYRadians;
    patrolEndZ = endZ;
    Reset();
    return true;
}

bool DroneBehavior::SetScale(float value)
{
    if (!std::isfinite(value) || value < .1f || value > 4)
    {
        return false;
    }
    scale = value;
    Reset();
    return true;
}

void DroneBehavior::Reset()
{
    position = spawn;
    aimPoint = {0, 0, 0};
    destructionDirection = {0, 0, 0};
    phase = DronePhase::Patrol;
    patrolRotY = spawnRotY;
    if (patrolEndZ < spawn.z)
        patrolRotY += glm::radians(180.f);
    rotY = patrolRotY;
    sensorRotY = weaponRotX = sensorSweepTime = 0.f;
    timer = 1.5;
    movingToEnd = true;
    isTurning = false;
    turnDegrees = 0.f;
    turnTime = 0.f;
}

void DroneBehavior::StartTracking()
{
    if (!Armed()) return;
    phase = DronePhase::Tracking;
    timer = 0;
}

Collider DroneBehavior::Bounds(ObjectId id, HitKind kind, const glm::vec3& low, const glm::vec3& high,
                               const glm::mat4& partTransform) const
{
    // 상자의 여덟 꼭짓점을 모델과 똑같이 회전시킨 뒤, 전체를 감싸는 상자를 만든다.
    glm::vec3 corners[8] = {{low.x, low.y, low.z},   {high.x, low.y, low.z},  {low.x, high.y, low.z},
                            {high.x, high.y, low.z}, {low.x, low.y, high.z},  {high.x, low.y, high.z},
                            {low.x, high.y, high.z}, {high.x, high.y, high.z}};

    glm::vec3 minimum(std::numeric_limits<float>::max());
    glm::vec3 maximum(std::numeric_limits<float>::lowest());
    const glm::mat4 world = WorldTransform() * partTransform;

    for (const glm::vec3& corner : corners)
    {
        const glm::vec3 worldCorner(world * glm::vec4(corner, 1.f));
        minimum = glm::min(minimum, worldCorner);
        maximum = glm::max(maximum, worldCorner);
    }
    return {id, kind, minimum, maximum, phase != DronePhase::Destroyed};
}

Collider DroneBehavior::Body() const
{
    return Bounds(500, HitKind::Body, {-1.385f, -0.3f, -0.475f}, {1.385f, 0.515f, 0.664f});
}

Collider DroneBehavior::Weapon() const
{
    auto box = Bounds(501, HitKind::Weapon, {-0.11f, -0.505f, 0.03f}, {0.11f, -0.275f, 0.655f}, WeaponTransform());
    box.enabled = Armed();
    return box;
}

glm::mat4 DroneBehavior::WorldTransform() const
{
    glm::mat4 world = glm::translate(glm::mat4(1), position);
    world = glm::rotate(world, rotY, glm::vec3(0, 1, 0));
    return glm::scale(world, glm::vec3(scale));
}

glm::mat4 DroneBehavior::SensorTransform() const
{
    glm::mat4 part = glm::translate(glm::mat4(1.f), SensorPivot);
    part = glm::rotate(part, sensorRotY, glm::vec3(0, 1, 0));
    return glm::translate(part, -SensorPivot);
}

glm::mat4 DroneBehavior::WeaponTransform() const
{
    glm::mat4 part = glm::translate(glm::mat4(1.f), WeaponPivot);
    part = glm::rotate(part, weaponRotX, glm::vec3(1, 0, 0));
    return glm::translate(part, -WeaponPivot);
}

glm::vec3 DroneBehavior::Muzzle() const
{
    return glm::vec3(WorldTransform() * WeaponTransform() * glm::vec4(MuzzleCenter, 1.f));
}

glm::vec3 DroneBehavior::PlayerAimPoint(const glm::vec3& eye) const
{
    // 카메라 한 점으로 선이 겹치지 않도록 드론 쪽 상체 표면 안쪽을 조준한다.
    glm::vec3 target = eye - glm::vec3(0.f, 0.15f, 0.f);
    const glm::vec3 muzzle = Muzzle();
    const glm::vec2 towardMuzzle(muzzle.x - eye.x, muzzle.z - eye.z);
    const float distance = glm::length(towardMuzzle);
    if (distance > 0.001f)
    {
        const float inset = std::min(player::Radius * 0.95f, distance * 0.5f);
        const glm::vec2 offset = towardMuzzle * (inset / distance);
        target.x += offset.x;
        target.z += offset.y;
    }
    return target;
}

bool DroneBehavior::Visible(const glm::vec3& target, const std::vector<Collider>& walls) const
{
    return glm::length(target - position) < 18 && !IsBlocked(Muzzle(), target, walls);
}

bool DroneBehavior::TurnToward(const glm::vec3& eye, float gameDeltaTime)
{
    const glm::vec3 direction = eye - position;
    if (direction.x * direction.x + direction.z * direction.z < 0.000001f)
        return false;

    const float targetRotY = std::atan2(direction.x, direction.z);
    // +179도에서 -179도로 바뀌어도 짧은 방향으로 회전한다.
    const float angleDiff = std::remainder(targetRotY - rotY, glm::radians(360.0f));
    // 남은 각도에 비례해 돌면 멀 때는 빠르고 가까울수록 느려져 넘치지 않는다. 최대 속도로 제한한다.
    const float follow = std::min(1.f, gameDeltaTime / DroneTurn.trackTurnTime);
    const float maxStep = glm::radians(DroneTurn.trackSpeed) * gameDeltaTime;
    float step = std::clamp(angleDiff * follow, -maxStep, maxStep);
    if (std::abs(angleDiff - step) <= glm::radians(DroneTurn.lockAngle))
        step = angleDiff;
    rotY += step;

    const float remainingYaw = angleDiff - step;
    const float sensorLimit = glm::radians(22.f);
    const glm::vec3 weaponMount(WorldTransform() * glm::vec4(WeaponPivot, 1.f));
    const glm::vec3 aim = PlayerAimPoint(eye) - weaponMount;
    const float distanceXZ = glm::length(glm::vec2(aim.x, aim.z));
    const float pitch = std::atan2(-aim.y, distanceXZ);
    // 포신을 위로 너무 들면 드론 몸체에 들어가므로 위쪽 각도를 작게 제한한다.
    const float weaponUpLimit = glm::radians(-12.f);
    const float weaponDownLimit = glm::radians(55.f);
    MoveJoints(std::clamp(remainingYaw, -sensorLimit, sensorLimit),
               std::clamp(pitch, weaponUpLimit, weaponDownLimit), gameDeltaTime);
    return std::abs(remainingYaw) <= glm::radians(DroneTurn.alignAngle);
}

void DroneBehavior::MoveJoints(float targetSensorRotY, float targetWeaponRotX, float gameDeltaTime)
{
    const float step = glm::radians(120.f) * gameDeltaTime;
    sensorRotY += std::clamp(targetSensorRotY - sensorRotY, -step, step);
    weaponRotX += std::clamp(targetWeaponRotX - weaponRotX, -step, step);
}

void DroneBehavior::MovingDrone(float gameDeltaTime, const std::vector<Collider>& walls)
{
    // 조준이 끝나면 멈췄던 순찰 방향과 회전 각도에서 이어간다.
    rotY = patrolRotY;
    if (patrolEndZ == spawn.z)
        return;

    if (isTurning)
    {
        // 진행 비율에 smoothstep을 걸어 천천히 출발하고 천천히 멈춘다.
        turnTime = std::min(DroneTurn.patrolTurnSeconds, turnTime + gameDeltaTime);
        const float progress = DroneTurn.patrolTurnSeconds > 0 ? turnTime / DroneTurn.patrolTurnSeconds : 1.f;
        turnDegrees = 180.f * progress * progress * (3.f - 2.f * progress);
        rotY += glm::radians(turnDegrees);
        if (progress >= 1.f)
        {
            patrolRotY = std::remainder(rotY, glm::radians(360.f));
            movingToEnd = !movingToEnd;
            isTurning = false;
            turnDegrees = 0.f;
            turnTime = 0.f;
        }
        return;
    }

    const float targetZ = movingToEnd ? patrolEndZ : spawn.z;
    const float remaining = targetZ - position.z;
    const float distance = 1.2f * gameDeltaTime;

    glm::vec3 next = position;
    if (std::abs(remaining) <= distance)
        next.z = targetZ;
    else
        next.z += std::copysign(distance, remaining);

    // 몸통과 무기의 크기까지 포함해 이번 이동 구간에 벽이 있는지 검사한다.
    const Collider body = Body();
    const Collider weapon = Weapon();
    const glm::vec3 low = glm::min(body.minimum, weapon.minimum) - position;
    const glm::vec3 high = glm::max(body.maximum, weapon.maximum) - position;
    for (const Collider& wall : walls)
    {
        Collider expandedWall = wall;
        expandedWall.minimum -= high;
        expandedWall.maximum -= low;
        float fraction = 0;
        if (SegmentHitsBox(position, next, expandedWall, fraction))
        {
            isTurning = true;
            return;
        }
    }
    position = next;
    isTurning = position.z == targetZ;
}

bool DroneBehavior::DetectPlayer(const glm::vec3& eye, const std::vector<Collider>& walls) const
{
    const glm::mat4 sensorWorld = WorldTransform() * SensorTransform();
    const glm::vec3 sensor_pos(sensorWorld * glm::vec4(LensCenter, 1.f));
    const glm::vec3 to_player = eye - sensor_pos;

    const float distance = glm::length(to_player);

    if (distance < 0.0001f || distance >= 18.f)
        return false;
    // 모델의 정면(+Z)을 현재 회전각만큼 돌려 렌즈가 보는 방향을 구한다.
    const glm::vec3 forward = glm::normalize(glm::vec3(sensorWorld * glm::vec4(0.f, 0.f, 1.f, 0.f)));
    const glm::vec3 player_dir = to_player / distance;

    const float facing = glm::dot(forward, player_dir);

    // 드론 정면에서 45도보다 벗어나 있으면 제외
    if (facing < std::cos(glm::radians(45.f)))
        return false;

    return !IsBlocked(sensor_pos, eye, walls);
}

bool DroneBehavior::Update(float gameDeltaTime, const glm::vec3& eye, const std::vector<Collider>& walls)
{
    if (!std::isfinite(gameDeltaTime) || gameDeltaTime <= 0 || !IsFinite(eye))
    {
        return false;
    }

    // 반환값 true는 "이번 프레임에 한 발 발사"라는 뜻이다.
    switch (phase)
    {
    case DronePhase::Patrol:
    {
        MovingDrone(gameDeltaTime, walls);
        sensorSweepTime = std::fmod(sensorSweepTime + gameDeltaTime, 3.f);
        const float sweep = glm::radians(12.f) * std::sin(glm::radians(120.f) * sensorSweepTime);
        MoveJoints(sweep, 0.f, gameDeltaTime);
        timer = std::max(0.0, timer - gameDeltaTime);
        if (timer <= 0 && DetectPlayer(eye, walls))
        {
            phase = DronePhase::Tracking;
        }
        break;
    }

    case DronePhase::Tracking:
    case DronePhase::Waiting:
    {
        const bool visible = Visible(eye, walls);
        const bool aligned = visible && TurnToward(eye, gameDeltaTime);
        if (phase == DronePhase::Waiting)
        {
            timer = std::max(0.0, timer - gameDeltaTime);
            if (timer > 0)
                break;
        }

        phase = visible ? DronePhase::Tracking : DronePhase::Patrol;
        // 회전한 총구에서도 사선이 열려 있을 때 조준을 시작한다.
        if (aligned)
        {
            const glm::vec3 target = PlayerAimPoint(eye);
            if (Visible(target, walls))
            {
                phase = DronePhase::Warning;
                timer = WarningDuration;
                aimPoint = target;
            }
        }
        break;
    }
    case DronePhase::Warning:
        timer -= gameDeltaTime;
        // 발사 직전에는 총구와 조준점을 함께 고정해 화면에 표시한 선을 사용한다.
        if (timer > AimLockDuration)
        {
            TurnToward(eye, gameDeltaTime);
            aimPoint = PlayerAimPoint(eye);
        }
        if (!Visible(aimPoint, walls))
        {
            phase = DronePhase::Patrol;
            timer = 0;
            break;
        }

        if (timer <= 0)
        {
            phase = DronePhase::Waiting;
            timer = 1.5;
            return true;
        }
        break;

    case DronePhase::Disarmed:
    case DronePhase::Destroyed:
        // 무기가 없거나 파괴된 드론은 이동·사격하지 않는다.
        break;
    }
    return false;
}

void DroneBehavior::Disarm()
{
    if (phase != DronePhase::Destroyed)
    {
        phase = DronePhase::Disarmed;
        timer = 0;
    }
}

void DroneBehavior::Destroy(const glm::vec3& direction)
{
    if (phase == DronePhase::Destroyed) return;
    const float length = glm::length(direction);
    destructionDirection = IsFinite(direction) && std::isfinite(length) && length > .0001f
        ? direction / length : glm::vec3(0);
    phase = DronePhase::Destroyed;
    timer = 0;
}
} // namespace aegis::combat
