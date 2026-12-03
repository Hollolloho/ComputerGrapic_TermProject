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

    // 포탑 탄
    float bulletRadius;
    glm::vec3 bulletColor;
};

inline constexpr TurretFireSettings TwinFire{
    .recoilDistance = .16f,
    .recoilKickTime = .04f,
    .recoilReturnTime = .35f,

    .heatColor = {1.f, .18f, .04f},
    .heatDuration = 1.6f,
    .heatRadius = .22f,
    .heatStrength = 2.2f,

    .flameTexture = "asset/effects/muzzle/flash-warm.png",
    .flameOriginU = 30.f / 256.f,
    .flameColor = {1.f, .85f, .7f},
    .flameLifetime = .09f,
    .flameLength = .55f,
    .flameWidth = .28f,
    .flameGrowth = .35f,

    .sparkColor = {1.f, .7f, .32f},
    .sparkCount = 7,
    .sparkLifetime = .32f,
    .sparkSize = .05f,
    .sparkSpeed = 3.2f,
    .sparkSpeedVariance = .45f,
    .sparkSpread = .45f,
    .sparkGravity = 6.f,
    .sparkStretch = 2.5f,
    .sparkShrink = .5f,

    .bulletRadius = .12f,
    .bulletColor = {.42f, .4f, .37f},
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

    TurretFireSettings settings{TwinFire};
    GLuint flameTexture{};
    GLint proceduralLocation{-1};
};
} // namespace aegis
