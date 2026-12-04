#pragma once
#include "gameplay/combat/combat.h"
#include <array>
#include <glm/mat4x4.hpp>

namespace aegis::combat
{
enum class TurretPhase
{
    Idle,
    Warning,
    Firing,
    Cooldown,
    Disarmed,
    Destroyed
};

enum class TurretType { SingleC, Twin };

// 포탑이 플레이어를 알아채고 돌아 쏘기까지의 조절 값. 각도는 도, 시간은 게임 시간 초이다.
struct TurretAimSettings
{
    // 회전: 임계 감쇠 스프링(처음에 빠르게 돌고 목표 근처에서 넘치지 않고 멈춘다)에 최대 속도 제한을 둔다.
    float turnTime; // 남은 각도의 대부분을 따라잡는 데 걸리는 시간. 작을수록 재빠르다.
    float yawSpeed; // 머리 좌우 회전 최대 속도(초당 도)
    float pitchSpeed; // 포신 상하 회전 최대 속도(초당 도)
    float lockAngle; // 남은 각도가 이 안이고 거의 멈췄으면 목표에 딱 맞춰 떨림을 없앤다
    float pitchMin; // 포신이 내려갈 수 있는 한계
    float pitchMax; // 포신이 올라갈 수 있는 한계
    float fireTolerance; // 포신과 고정 조준점의 각도 차이가 이 안일 때만 쏜다

    // 사격 주기
    float warningSeconds; // 조준점을 고정한 뒤 쏘기까지의 경고 시간
    float cooldownSeconds; // 쏜 뒤 다음 조준까지
    float twinShotInterval; // 쌍포신의 두 번째 탄 간격
    float detectRange; // 이 거리 안에서 보이는 플레이어만 조준한다(m)
};

inline const TurretAimSettings TurretAim{
    .turnTime = .06f,
    .yawSpeed = 900.f,
    .pitchSpeed = 600.f,
    .lockAngle = .25f,
    .pitchMin = -75.f,
    .pitchMax = 75.f,
    .fireTolerance = 2.f,
    .warningSeconds = 1.5f,
    .cooldownSeconds = 1.8f,
    .twinShotInterval = .15f,
    .detectRange = 18.f,
};

class FixedTurret
{
public:
    static constexpr ObjectId BodyId = 502, WeaponId = 503, ShotId = 901;
    static const int TargetCount = 5;
    bool SetPosition(const glm::vec3& point);
    void Configure(TurretType model, const glm::vec3& point, ObjectId index = 0,
                   float rotYDegrees = 0, float initialDelay = 0);
    TurretType Type() const { return type; }
    ObjectId BodyTarget() const { return BodyId + 2 * number; }
    ObjectId WeaponTarget() const { return WeaponId + 2 * number; }
    ObjectId ShotSource() const { return ShotId + number; }
    void Reset();
    bool Update(float gameDeltaTime, const glm::vec3& eye, const std::vector<Collider>& walls);
    void Disarm();
    void Destroy();

    bool Alive() const
    {
        return phase != TurretPhase::Destroyed;
    }

    bool Armed() const
    {
        return Alive() && phase != TurretPhase::Disarmed;
    }

    TurretPhase Phase() const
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

    glm::vec3 Muzzle() const;
    glm::vec3 Muzzle(int barrel) const;
    glm::mat4 HeadTransform() const;
    glm::mat4 BarrelTransform() const;
    float BarrelOffset(int barrel) const;
    // 해당 포신이 마지막으로 발사한 뒤 지난 게임 시간. 발사 연출에 쓴다.
    float ShotAge(int barrel) const { return shotAge[barrel]; }
    // 경고 단계의 진행 비율(0~1). 경고 중이 아니면 0이다. 조준 표시를 점점 밝히는 데 쓴다.
    float WarningProgress() const
    {
        if (phase != TurretPhase::Warning || TurretAim.warningSeconds <= 0)
            return 0;
        const float left = timer > 0 ? timer : 0;
        return 1 - left / TurretAim.warningSeconds;
    }
    bool HasBarrels() const { return Alive() ? Armed() : destroyedArmed; }
    Collider Body() const;
    Collider Weapon(int barrel = 0) const;
    std::array<Collider, TargetCount> Targets() const;

private:
    bool Fire(const std::vector<Collider>& walls);
    // 현재 머리·포신 각도를 target 쪽으로 최대 회전 속도만큼 돌린다.
    void TurnToward(const glm::vec3& target, float gameDeltaTime);
    bool AimedAt(const glm::vec3& target) const;
    glm::vec3 Pivot() const;

    glm::vec3 position{-1.55f, 0, -15.9f}, aimPoint{0}, direction{0, 0, 1};
    float yaw{}, pitch{}; // direction을 만드는 현재 회전 각도(라디안)
    float yawVelocity{}, pitchVelocity{}; // 현재 회전 속도(라디안/초)
    TurretPhase phase{TurretPhase::Idle};
    float timer{};
    TurretType type{TurretType::SingleC};
    ObjectId number{};
    float spawnRotY{};
    float firstAimDelay{};
    int firingBarrel{};
    std::array<float, 2> shotAge{1e3f, 1e3f};
    bool destroyedArmed{};
};
} // namespace aegis::combat
