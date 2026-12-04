#pragma once
#include "gameplay/rendering/primitive_view.h"
#include "gameplay/turret/fixed_turret.h"
#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

namespace aegis
{
// 쌍포신 포탑 발사 연출의 모든 조절 값. 시간은 모두 게임 시간(초)이다.
struct TurretFireSettings
{
    // 포신 교대 반동
    float recoilDistance; // 포신이 뒤로 밀리는 거리
    float recoilKickTime; // 최대로 밀릴 때까지
    float recoilReturnTime; // 제자리로 돌아올 때까지

    // 포신 끝 열기
    glm::vec3 heatColor;
    float heatDuration; // 완전히 식을 때까지
    float heatRadius; // 총구에서 달아오르는 범위
    float heatStrength;

    // 총구 화염. 텍스처는 오른쪽(+U)을 향하고 flameOriginU 위치가 총구에 붙는다.
    const char* flameTexture;
    float flameOriginU;
    glm::vec3 flameColor;
    float flameLifetime;
    float flameLength;
    float flameWidth;
    float flameGrowth; // 수명 동안 커지는 비율

    // 불꽃. 텍스처 없이 셰이더가 부드러운 타원으로 그린다.
    glm::vec3 sparkColor;
    int sparkCount;
    float sparkLifetime;
    float sparkSize;
    float sparkSpeed;
    float sparkSpeedVariance; // 0이면 모두 같은 속도, 1이면 0~sparkSpeed
    float sparkSpread; // 포신 방향에서 퍼지는 정도
    float sparkGravity;
    float sparkStretch; // 진행 방향 길이 / 폭
    float sparkShrink; // 수명 끝에서 줄어드는 비율

    // 몸체 빨간 센서의 경고·발사 발광(turret_model 셰이더의 uWarning 배율)
    float warningMin; // 조준을 시작한 순간의 밝기. 경고가 끝날 때 1이 된다.
    float warningBlinkRate; // 초당 깜빡임. 경고 끝으로 갈수록 두 배까지 빨라진다.
    float warningBlinkDepth; // 깜빡일 때 어두워지는 비율(0~1)
    float fireFlashStrength; // 쏜 순간 더하는 밝기
    float fireFlashTime; // 그 밝기가 사라질 때까지

    // 총구에서 잠깐 번쩍이는 둥근 빛
    glm::vec3 glowColor;
    float glowSize; // 지름(m)
    float glowLifetime;

    // 경고 중 포신에서 고정 조준점까지 그리는 조준 레이저
    glm::vec3 aimLineColor;
    float aimLineWidth; // 굵기(m)
    float aimLineAlphaMin; // 경고를 시작할 때 불투명도
    float aimLineAlphaMax; // 쏘기 직전 불투명도
    float aimLineStopShort; // 조준점(플레이어 눈) 앞에서 이만큼 끊어 화면을 가로지르지 않게 한다(m)

    // 포탑 탄(예광탄). 금빛 몸통에 뜨거운 흰 심, 지나간 자리에 주황 궤적과 불티를 남긴다.
    float bulletWidth; // 탄 모델 가로·세로 배율(모델 폭 1.7 기준)
    float bulletLength; // 탄 모델 길이 배율(모델 길이 3.9 기준)
    glm::vec3 bulletColor; // 몸통 금빛
    glm::vec3 bulletHotColor; // 정면에서 보이는 뜨거운 심
    bool bulletTrail; // 주황 궤적·불티를 그린다
};

inline constexpr TurretFireSettings TwinFire{
    .recoilDistance = .22f,
    .recoilKickTime = .03f,
    .recoilReturnTime = .28f,

    .heatColor = {1.f, .18f, .04f},
    .heatDuration = 1.6f,
    .heatRadius = .22f,
    .heatStrength = 2.2f,

    .flameTexture = "asset/effects/muzzle/flash-warm.png",
    .flameOriginU = 30.f / 256.f,
    .flameColor = {1.f, .85f, .7f},
    .flameLifetime = .08f,
    .flameLength = .85f,
    .flameWidth = .42f,
    .flameGrowth = .35f,

    .sparkColor = {1.f, .7f, .32f},
    .sparkCount = 12,
    .sparkLifetime = .32f,
    .sparkSize = .05f,
    .sparkSpeed = 4.5f,
    .sparkSpeedVariance = .45f,
    .sparkSpread = .45f,
    .sparkGravity = 6.f,
    .sparkStretch = 2.5f,
    .sparkShrink = .5f,

    .warningMin = .4f,
    .warningBlinkRate = 6.f,
    .warningBlinkDepth = .45f,
    .fireFlashStrength = 2.5f,
    .fireFlashTime = .12f,

    .glowColor = {1.f, .62f, .22f},
    .glowSize = 1.1f,
    .glowLifetime = .06f,

    .aimLineColor = {1.f, .45f, .1f},
    .aimLineWidth = .04f,
    .aimLineAlphaMin = .3f,
    .aimLineAlphaMax = 1.f,
    .aimLineStopShort = .8f,

    .bulletWidth = .05f,
    .bulletLength = .1f,
    .bulletColor = {1.f, .6f, .16f},
    .bulletHotColor = {1.f, .95f, .78f},
    .bulletTrail = true,
};

// 반동(0~1)과 열기(0~1)를 발사 뒤 경과 시간으로 계산한다.
float TurretRecoil(const TurretFireSettings& settings, float shotAge);
float TurretHeat(const TurretFireSettings& settings, float shotAge);
// 반동만큼 뒤로 밀린 포신 좌표계.
glm::mat4 RecoiledBarrel(const combat::FixedTurret& turret, int barrel, const TurretFireSettings& settings);
glm::vec3 RecoiledMuzzle(const combat::FixedTurret& turret, int barrel, const TurretFireSettings& settings);

class TurretFireEffect : private PrimitiveView
{
public:
    bool Init(const std::filesystem::path& root, const TurretFireSettings& settings = TwinFire);
    void Draw(const glm::mat4& projection, const glm::mat4& view, const combat::FixedTurret& turret) const;
    void Clear();

private:
    void DrawSprite(const glm::mat4& projection, const glm::vec3& center, const glm::vec2& size, float angle,
                    const glm::vec4& color) const;
    // view 공간의 두 점을 잇는 가는 빛줄기.
    void DrawBeam(const glm::mat4& projection, const glm::vec3& start, const glm::vec3& end, float width,
                  const glm::vec4& color) const;

    TurretFireSettings settings{TwinFire};
    GLuint flameTexture{};
    GLint proceduralLocation{-1};
};
} // namespace aegis
