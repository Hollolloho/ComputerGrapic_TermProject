#pragma once
#include "gameplay/rendering/primitive_view.h"
#include <glm/vec3.hpp>
#include <vector>

namespace aegis
{
namespace combat
{
class FixedTurret;
class DroneBehavior;
class Midboss;
}

// 레이저(포탑 조준선, 드론 조준선, 중간 보스 빔)가 플레이어를 겨누는 동안 화면 가장자리를 연한 붉은색으로 물들이는 조절 값.
// 시간은 게임 시간(초)이다.
struct TargetVignetteSettings
{
    glm::vec3 color; // 연한 붉은색
    float edgeStart; // 화면 중심~모서리 거리 비율(0~1)에서 물들기 시작하는 곳
    float edgeEnd; // 가장 짙어지는 곳(1보다 크면 모서리에서도 다 짙어지지 않는다)
    float maxAlpha; // 조준이 끝날 무렵 가장자리 불투명도
    float startShare; // 조준을 막 시작했을 때의 세기(경고가 끝날 때 1이 된다)
    float stackShare; // 둘째 포탑부터 하나마다 더하는 세기
    float maxStack; // 여러 포탑이 동시에 조준해도 넘지 않는 세기
    float fadeInSpeed; // 초당 세기가 올라가는 양
    float fadeOutSpeed; // 초당 세기가 내려가는 양
    float pulseAlpha; // 조준하던 포탑이 쏜 순간 더하는 불투명도
    float pulseTime; // 그 번쩍임이 사라지는 시간
    float beatRate; // 조준당하는 동안 가장자리가 두근거리는 초당 횟수(경고 끝으로 갈수록 두 배까지 빨라진다)
    float beatDepth; // 두근거릴 때 어두워지는 비율(0~1)
    float aimRadius; // 고정 조준점이 플레이어 눈에서 이 거리(m) 안이면 레이저가 닿은 것으로 본다
    float beamRadius; // 중간 보스 빔 중심선이 플레이어 눈에서 이 거리(m) 안이면 겨눈 것으로 본다(빔은 눈보다 조금 아래 몸통을 겨눈다)
    float beamHoldPulse; // 발사 중인 빔이 플레이어에게 닿아 있는 동안 유지하는 번쩍임(0~1)
};

inline const TargetVignetteSettings TargetVignette{
    .color = {1.f, .32f, .28f},
    .edgeStart = .3f,
    .edgeEnd = 1.1f,
    .maxAlpha = .5f,
    .startShare = .5f,
    .stackShare = .35f,
    .maxStack = 1.35f,
    .fadeInSpeed = 5.f,
    .fadeOutSpeed = 2.5f,
    .pulseAlpha = .35f,
    .pulseTime = .35f,
    .beatRate = 2.5f,
    .beatDepth = .35f,
    .aimRadius = 1.f,
    .beamRadius = 1.6f,
    .beamHoldPulse = .45f,
};

// 레이저 하나가 이번 프레임에 플레이어를 얼마나 겨누는지. 모든 레이저 종류가 이 형태로 같은 비네트에 알린다.
struct LaserTarget
{
    float strength; // 0이면 겨누지 않음. 겨누면 startShare(시작)~1(발사 직전·발사 중)
    bool fired; // 이번 프레임에 플레이어 쪽으로 쐈다(한 번 번쩍임)
    bool hold; // 발사 중인 빔이 지금 플레이어에게 닿아 있다(번쩍임 유지)
};

// 레이저 종류별로 "플레이어를 겨누는 중"을 판단한다.
LaserTarget TurretLaserTarget(const combat::FixedTurret& turret, const glm::vec3& eye, float gameDeltaTime,
                              const TargetVignetteSettings& settings = TargetVignette);
LaserTarget DroneLaserTarget(const combat::DroneBehavior& drone, const glm::vec3& eye,
                             const TargetVignetteSettings& settings = TargetVignette);
LaserTarget MidbossLaserTarget(const combat::Midboss& boss, const glm::vec3& eye,
                               const TargetVignetteSettings& settings = TargetVignette);

// 화면 전체 사각형 하나를 가장자리만 물들여 그린다. 세기는 Update에서 레이저들이 알린 값으로 정한다.
class TargetVignetteView : private PrimitiveView
{
public:
    bool Init(const std::filesystem::path& root, const TargetVignetteSettings& settings = TargetVignette);
    void Reset();
    void Update(float gameDeltaTime, const std::vector<LaserTarget>& lasers);
    void Draw(float aspect) const;
    void Clear();
    float Level() const { return level; }
    float Pulse() const { return pulse; }

private:
    TargetVignetteSettings settings{TargetVignette};
    GLint aspectLocation{-1};
    GLint edgeLocation{-1};
    float level{}; // 현재 세기(0~maxStack)
    float pulse{}; // 발사 번쩍임(0~1)
    float beatTime{}; // 두근거림 위상(초). 조준당하지 않으면 0으로 돌아간다.
    float beatSpeed{1.f}; // 지금 두근거림 빠르기 배율(1~2)
};
} // namespace aegis
