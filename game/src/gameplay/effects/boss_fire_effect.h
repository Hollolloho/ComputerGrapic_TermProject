#pragma once
#include "gameplay/rendering/primitive_view.h"
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <vector>

namespace aegis
{
// 전자기장 고리 한 겹. 텍스처는 사격 방향에 수직인 평면에 놓인다.
struct BossFieldLayer
{
    const char* texture;
    float startRadius; // 발사 순간의 반지름
    float endRadius; // 수명 끝의 반지름
    float spinSpeed; // 초당 회전(라디안). 부호가 회전 방향이다.
    float phaseOffset; // 처음 각도(라디안). 두 겹의 무늬가 겹치지 않게 어긋낸다.
    float forwardOffset; // 총구에서 사격 방향으로 띄우는 거리
    float alpha;
    float gain; // 텍스처 밝기를 키우는 배율. Kenney 텍스처는 회색이라 1보다 크게 준다.
};

// 보스 발사 연출의 모든 조절 값. 시간은 모두 게임 시간(초)이다.
struct BossFireSettings
{
    float lifetime; // 고리가 모두 사라질 때까지
    float fadeInTime; // 처음 밝아질 때까지
    glm::vec3 color; // 청자색 전자기장. 드론(빨강)·포탑(주황)과 구분된다.
    float hotMix; // 밝은 부분을 흰색으로 달아오르게 섞는 정도
    bool easeOutSpread; // true면 처음에 빠르게 퍼지고, false면 일정한 속도로 퍼진다(파동 반경과 맞출 때).

    // 고리가 놓이는 평면의 법선. {0,0,0}이면 발사 방향을 쓰고, {0,1,0}이면 바닥에 눕는다.
    // 각 층의 forwardOffset은 이 법선 쪽으로 띄우는 거리다(바닥에서는 z-fighting을 피하는 높이).
    glm::vec3 fieldNormal;
    BossFieldLayer forwardField; // 정방향으로 도는 고리
    BossFieldLayer reverseField; // 역방향으로 도는 고리

    // 방사형 번개. 시트는 columns x rows 칸이고 firstFrame부터 frameCount칸을 차례로 재생한다.
    const char* lightningTexture;
    int lightningColumns;
    int lightningRows;
    int lightningFirstFrame;
    int lightningFrameCount;
    glm::vec3 lightningColor;
    float lightningAlpha;
    float lightningGain;
    float lightningLifetime; // 한 번의 번개가 끝까지 재생되는 시간
    float lightningRadius;
    float lightningForwardOffset; // lightningNormal 쪽으로 띄우는 거리
    glm::vec3 lightningNormal; // {0,0,0}이면 발사 방향을 쓴다.
    glm::vec3 lightningWorldOffset; // 발사 위치에서 번개 중심까지의 월드 좌표 차이(예: 바닥에서 코어 중심 높이까지)
    float lightningScatterRadius; // 0이면 가운데, 크면 번개마다 다른 방향으로 이만큼 떨어져 터진다.
    int lightningBursts; // 한 번 발사에 터지는 번개 수
    float lightningBurstDelay; // 번개 사이의 시간 간격
    float lightningBurstTurn; // 번개마다 돌려 놓는 각도(라디안)

    int maxEffects; // 동시에 남는 연출 수의 상한
};

// 보스 레이저 발사의 청자색 전자기장. 두 고리가 서로 반대로 돌며 퍼지고 그 위에 번개가 터진다.
inline constexpr BossFireSettings BossEmField{
    .lifetime = .9f,
    .fadeInTime = .06f,
    .color = {.42f, .26f, 1.f},
    .hotMix = .2f,
    .easeOutSpread = true,

    .fieldNormal = {0.f, 0.f, 0.f},
    .forwardField =
        {
            .texture = "asset/effects/boss_fire/kenney_twirl_02.png",
            .startRadius = .3f,
            .endRadius = 1.15f,
            .spinSpeed = 7.f,
            .phaseOffset = 0.f,
            .forwardOffset = .45f,
            .alpha = 1.f,
            .gain = 2.2f,
        },
    .reverseField =
        {
            .texture = "asset/effects/boss_fire/kenney_magic_02.png",
            .startRadius = .55f,
            .endRadius = 1.75f,
            .spinSpeed = -4.5f,
            .phaseOffset = .63f, // 오각형 무늬의 반 칸만큼 어긋낸다.
            .forwardOffset = .3f,
            .alpha = .9f,
            .gain = 2.f,
        },

    .lightningTexture = "asset/effects/boss_fire/spark_radial_spritesheet_13rice.png",
    .lightningColumns = 4,
    .lightningRows = 2,
    .lightningFirstFrame = 1,
    .lightningFrameCount = 6,
    .lightningColor = {.6f, .42f, 1.f},
    .lightningAlpha = 1.f,
    .lightningGain = 1.f,
    .lightningLifetime = .3f,
    .lightningRadius = .85f,
    .lightningForwardOffset = .6f,
    .lightningNormal = {0.f, 0.f, 0.f},
    .lightningWorldOffset = {0.f, 0.f, 0.f},
    .lightningScatterRadius = 0.f,
    .lightningBursts = 3,
    .lightningBurstDelay = .12f,
    .lightningBurstTurn = 2.1f,

    .maxEffects = 8,
};

// 코어 자기장 공격의 전자기장. 두 고리는 코어 바닥 중심에서 파동과 같은 속도로 바닥을 따라 퍼지고,
// 번개는 엄폐물 위로도 보이도록 코어 중심 높이에서 플레이어 쪽을 향해 코어 둘레로 터진다.
// 발사 방향에는 코어에서 플레이어를 향하는 수평 방향이 들어온다.
// lifetime·endRadius는 MagneticConfig의 pulseSeconds(1초)·radius(코어실 반지름 10)에 맞춘 값이다.
inline constexpr BossFireSettings BossEmGround{
    .lifetime = 1.f,
    .fadeInTime = .08f,
    .color = {.42f, .26f, 1.f},
    .hotMix = .2f,
    .easeOutSpread = false,

    .fieldNormal = {0.f, 1.f, 0.f},
    .forwardField =
        {
            .texture = "asset/effects/boss_fire/kenney_twirl_02.png",
            .startRadius = 1.f,
            .endRadius = 10.f,
            .spinSpeed = 1.6f,
            .phaseOffset = 0.f,
            .forwardOffset = .04f,
            .alpha = 1.f,
            .gain = 1.8f,
        },
    .reverseField =
        {
            .texture = "asset/effects/boss_fire/kenney_magic_02.png",
            .startRadius = .6f,
            .endRadius = 6.5f,
            .spinSpeed = -2.2f,
            .phaseOffset = .63f,
            .forwardOffset = .06f,
            .alpha = .9f,
            .gain = 2.f,
        },

    .lightningTexture = "asset/effects/boss_fire/spark_radial_spritesheet_13rice.png",
    .lightningColumns = 4,
    .lightningRows = 2,
    .lightningFirstFrame = 1,
    .lightningFrameCount = 6,
    .lightningColor = {.6f, .42f, 1.f},
    .lightningAlpha = 1.f,
    .lightningGain = 1.f,
    .lightningLifetime = .35f,
    .lightningRadius = 1.3f,
    .lightningForwardOffset = 1.6f, // 코어 기둥(반폭 1.35) 바로 앞에 띄워 기둥에 가려지지 않게 한다.
    .lightningNormal = {0.f, 0.f, 0.f},
    .lightningWorldOffset = {0.f, 3.15f, 0.f}, // 캠페인 배치의 coreCenter 높이
    .lightningScatterRadius = 1.9f,
    .lightningBursts = 6,
    .lightningBurstDelay = .09f,
    .lightningBurstTurn = 2.2f,

    .maxEffects = 4,
};

// 발사 위치·방향과 설정만으로 그리는 발사 연출. 게임 시간으로 진행해 느린 시간에는 함께 느려진다.
class BossFireEffect : private PrimitiveView
{
public:
    bool Init(const std::filesystem::path& root, const BossFireSettings& settings = BossEmField);
    void Reset();
    void OnFire(const glm::vec3& muzzle, const glm::vec3& direction);
    void Update(float gameDeltaTime);
    void Draw(const glm::mat4& viewProjection) const;
    void Clear();

private:
    struct Burst
    {
        glm::vec3 center;
        glm::vec3 direction;
        float age;
    };

    void DrawQuad(const glm::mat4& viewProjection, const glm::vec3& center, const glm::vec3& normal, float radius,
                  float angle, const glm::vec4& color) const;
    void DrawField(const glm::mat4& viewProjection, const Burst& burst, const BossFieldLayer& layer,
                   GLuint texture) const;
    void DrawLightning(const glm::mat4& viewProjection, const Burst& burst) const;
    float Lifetime() const;

    BossFireSettings settings{BossEmField};
    GLuint forwardTexture{};
    GLuint reverseTexture{};
    GLuint lightningTexture{};
    GLint frameLocation{-1};
    GLint hotLocation{-1};
    GLint gainLocation{-1};
    std::vector<Burst> bursts;
};
} // namespace aegis
