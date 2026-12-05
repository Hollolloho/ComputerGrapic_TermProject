// 드론의 순찰, 경고, 조준과 사격 시점을 계산한다.
#pragma once
#include "gameplay/combat/combat.h"
#include <glm/mat4x4.hpp>

namespace aegis::combat
{
enum class DronePhase
{
    Patrol,
    Tracking,
    Warning,
    Waiting,
    Disarmed,
    Destroyed
};

// 드론 몸체 회전의 조절 값. 각도는 도, 시간은 게임 시간 초이다.
struct DroneTurnSettings
{
    // 플레이어 쪽으로 돌기: 남은 각도를 따라잡되 최대 속도를 넘지 않고, 목표 근처에서 부드럽게 멈춘다.
    float trackTurnTime; // 남은 각도의 대부분을 따라잡는 시간. 작을수록 재빠르다.
    float trackSpeed; // 최대 회전 속도(초당 도)
    float alignAngle; // 남은 각도가 이 안이면 조준 경고를 시작한다
    float lockAngle; // 남은 각도가 이 안이면 목표에 딱 맞춰 떨림을 없앤다

    // 순찰 끝에서 뒤로 도는 180도 회전. 천천히 출발해 빨라졌다가 천천히 멈춘다.
    float patrolTurnSeconds; // 180도를 다 도는 시간
};

inline const DroneTurnSettings DroneTurn{
    .trackTurnTime = .08f,
    .trackSpeed = 240.f,
    .alignAngle = 1.5f,
    .lockAngle = .25f,
    .patrolTurnSeconds = 1.2f,
};

// 상태 하나와 남은 시간으로 행동을 결정한다. 느린 세계 시간을 전달받는다.
class DroneBehavior
{
public:
    bool SetScale(float value);

    float Scale() const
    {
        return scale;
    }

    void Reset();
    void StartTracking();
    bool SetSpawn(const glm::vec3& point, float rotYRadians, float endZ);
    bool Update(float gameDeltaTime, const glm::vec3& eye, const std::vector<Collider>& walls);
    void Disarm();
    void Destroy(const glm::vec3& direction = glm::vec3(0));
    const glm::vec3& DestructionDirection() const { return destructionDirection; }

    DronePhase Phase() const
    {
        return phase;
    }

    const glm::vec3& Position() const
    {
        return position;
    }

    const glm::vec3& AimPoint() const
    {
        return aimPoint;
    }

    float WarningElapsed() const;
    // 경고 단계의 진행 비율(0~1). 경고 중이 아니면 0이다.
    float WarningProgress() const;

    float RotationYRadians() const
    {
        return rotY;
    } // Radians; model front is +Z.

    glm::mat4 WorldTransform() const;
    glm::mat4 SensorTransform() const;
    glm::mat4 WeaponTransform() const;
    glm::vec3 Muzzle() const;
    Collider Body() const;
    Collider Weapon() const;

    bool Armed() const
    {
        return phase != DronePhase::Disarmed && phase != DronePhase::Destroyed;
    }

private:
    Collider Bounds(ObjectId id, HitKind kind, const glm::vec3& low, const glm::vec3& high,
                    const glm::mat4& partTransform = glm::mat4(1.f)) const;
    glm::vec3 PlayerAimPoint(const glm::vec3& eye) const;
    bool Visible(const glm::vec3& target, const std::vector<Collider>& walls) const;
    bool TurnToward(const glm::vec3& eye, float gameDeltaTime);
    void MoveJoints(float targetSensorRotY, float targetWeaponRotX, float gameDeltaTime);
    void MovingDrone(float gameDeltaTime, const std::vector<Collider>& walls);

    bool DetectPlayer(const glm::vec3& eye, const std::vector<Collider>& walls) const;

    glm::vec3 spawn{-0.65f, 1.8f, -10};
    float spawnRotY{};
    float patrolEndZ{-10.f};
    float patrolRotY{};
    float scale{1};
    glm::vec3 position{-0.65f, 1.8f, -10};
    glm::vec3 aimPoint{0};
    glm::vec3 destructionDirection{0};
    DronePhase phase{DronePhase::Patrol};
    float rotY{};
    float sensorRotY{}, weaponRotX{}, sensorSweepTime{};
    double timer{1.5};
    bool movingToEnd{true};
    bool isTurning{};
    float turnDegrees{}; // 순찰 끝 회전에서 지금까지 돈 각도(0~180)
    float turnTime{}; // 순찰 끝 회전을 시작한 뒤 지난 시간
};
} // namespace aegis::combat
