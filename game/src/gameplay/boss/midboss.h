#pragma once

#include "boss_geometry.h"

namespace aegis::combat
{
enum class LaserPhase { Waiting, Charging, Firing, Cooling, Defeated };

struct MidbossBeam
{
    glm::vec3 origin{}, direction{}, right{}, up{};
    float length{}, halfWidth{};
};

// E형 중간 보스의 공격 주기와 코어 사격 조절 값. 시간은 주기 안의 게임 시간(초)이다.
struct MidbossSettings
{
    double chargeStart; // 대기 → 충전
    double fireStart; // 충전 → 레이저 발사
    double coolingStart; // 발사 → 냉각. 냉각 내내 코어가 열려 있고 맞힐 때마다 한 대로 센다.
    double cycleEnd; // 냉각이 끝나고 다시 대기로
    int coreHitsToKill; // 코어를 이만큼 맞히면 바로 쓰러진다(여러 냉각에 걸쳐 쌓인다)
};

inline const MidbossSettings MidbossTuning{
    .chargeStart = 1.0,
    .fireStart = 4.0,
    .coolingStart = 6.0,
    .cycleEnd = 10.0,
    .coreHitsToKill = 6,
};

class Midboss
{
public:
    void SetMount(const glm::vec3& position, float scale);
    void Clear();
    void Reset();
    int Update(float gameDeltaTime, const glm::vec3& eye, const std::vector<Collider>& walls);

    LaserPhase Phase() const;
    float ChargeProgress() const;
    bool Enabled() const { return enabled; }
    bool Alive() const { return enabled && coreHits < MidbossTuning.coreHitsToKill; }
    int CoreHits() const { return coreHits; }
    const BossPose& Pose() const { return pose; }
    glm::vec3 Position() const { return glm::vec3(root[3]); }
    const MidbossBeam& Beam() const { return beam; }
    bool FindHit(const glm::vec3& start, const glm::vec3& end, Hit& hit) const;
    void HitCore();
    // 냉각 동안 코어가 계속 열려 있어 몇 발이든 맞힐 수 있다.
    bool CoreExposed() const { return Phase() == LaserPhase::Cooling; }

    static const int DamagePerTick = 25;
    static const ObjectId CoreId = 54001;

private:
    void UpdatePose();
    void SetBeamDirection(const glm::vec3& direction);
    void AimAt(const glm::vec3& eye, float gameDeltaTime);
    void ClipBeam(const std::vector<Collider>& walls);

    BossPose pose{};
    glm::mat4 root{1};
    MidbossBeam beam;
    glm::vec3 previousEye{};
    double cycleTime{};
    int coreHits{};
    bool enabled{}, hasPreviousEye{};
};
} // namespace aegis::combat
