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

// 바닥을 따라 퍼지는 파동 앞부분의 들쭉날쭉한 전기 선. 텍스처 없이 셰이더가 그린다.
// 반지름은 lifetime 동안 startRadius에서 endRadius까지 일정한 속도로 커진다(실제 파동 반경과 맞춘다).
struct BossWaveFront
{
    bool enabled;
    float startRadius;
    float endRadius;
    float lineWidth; // 앞선 전기 선의 두께(m)
    float jagAmplitude; // 선이 앞뒤로 들쭉날쭉한 폭(m)
    float jagCount; // 한 바퀴에 꺾이는 횟수
    float flickerRate; // 초당 꺾임 모양이 바뀌는 횟수. 클수록 지지직거린다.
    float trailLength; // 앞부분 뒤로 남는 빛의 길이(m)
    float trailStrength; // 뒤에 남는 빛의 밝기(선 밝기 대비)
    float streakStrength; // 앞부분 뒤로 뻗는 가는 방전 줄기의 밝기
    float fadeOutStart; // 수명 비율이 이 값을 넘으면 사라지기 시작한다
    float height; // 바닥에서 띄우는 높이(z-fighting 방지)
    glm::vec3 color;
    float alpha;
    float gain;
};

// 파동 앞부분을 따라 바닥에 눕혀 흩뿌리는 번개 스프라이트. 시트는 BossFireSettings의 lightning 시트를 쓴다.
struct BossFloorArcs
{
    int count; // 둘레에 놓는 번개 수. 0이면 그리지 않는다.
    float lagMin; // 파동 앞부분에서 뒤로 처지는 거리 범위(m). 작을수록 앞부분에 붙는다.
    float lagMax;
    float sizeMin; // 번개 사각형 반지름 범위(m)
    float sizeMax;
    float sizeGrowth; // 수명 끝에서 크기 배율(파동이 커질수록 번개도 커진다)
    float angleJitter; // 번개 사이 간격에 더하는 각도 흔들림 비율(0~1)
    float frameRate; // 초당 시트 칸 수. 한 바퀴 돌 때마다 위치를 다시 뽑아 지지직거린다.
    float trailFade; // 뒤로 처진 번개일수록 어두워지는 정도(0~1)
    float fadeOutStart;
    float height;
    glm::vec3 color;
    float alpha;
    float gain;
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

    // 바닥 파동용. 기본값은 꺼짐이라 기존 설정은 그대로 동작한다.
    BossWaveFront waveFront{};
    BossFloorArcs floorArcs{};
};

// 보스 발사의 청자색 전자기장. 두 고리가 서로 반대로 돌며 퍼지고, 설정에 따라 공중 번개·바닥 전기 선·바닥 번개를 더한다.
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

// 코어 자기장 공격의 바닥 전기 연출. 모든 층이 바닥에 누워 코어 바닥 중심에서 실제 파동과 같은 속도로 퍼진다.
// 앞부분은 들쭉날쭉한 전기 선(waveFront)과 그 위에 흩뿌린 번개(floorArcs)가 가장 밝고, 뒤로 갈수록 어두워진다.
// 두 고리는 은은한 자기장 바탕으로만 깔고, 공중 번개(lightningBursts)는 쓰지 않는다.
// lifetime·endRadius는 MagneticConfig의 pulseSeconds(1초)·radius(코어실 반지름 10)에 맞춘 값이다.
inline constexpr BossFireSettings BossEmGround{
    .lifetime = 1.f,
    .fadeInTime = .05f,
    .color = {.42f, .26f, 1.f},
    .hotMix = .35f,
    .easeOutSpread = false,

    .fieldNormal = {0.f, 1.f, 0.f},
    .forwardField =
        {
            .texture = "asset/effects/boss_fire/kenney_twirl_02.png",
            .startRadius = .5f,
            .endRadius = 10.f,
            .spinSpeed = .9f,
            .phaseOffset = 0.f,
            .forwardOffset = .03f,
            .alpha = .2f,
            .gain = 1.5f,
        },
    .reverseField =
        {
            .texture = "asset/effects/boss_fire/kenney_magic_02.png",
            .startRadius = .4f,
            .endRadius = 10.f,
            .spinSpeed = -1.2f,
            .phaseOffset = .63f,
            .forwardOffset = .04f,
            .alpha = .18f,
            .gain = 1.5f,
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
    .lightningForwardOffset = 0.f,
    .lightningNormal = {0.f, 0.f, 0.f},
    .lightningWorldOffset = {0.f, 0.f, 0.f},
    .lightningScatterRadius = 0.f,
    .lightningBursts = 0, // 코어 몸 둘레의 공중 번개는 쓰지 않는다.
    .lightningBurstDelay = 0.f,
    .lightningBurstTurn = 0.f,

    .maxEffects = 4,

    .waveFront =
        {
            .enabled = true,
            .startRadius = 0.f,
            .endRadius = 10.f,
            .lineWidth = .1f,
            .jagAmplitude = .25f,
            .jagCount = 56.f,
            .flickerRate = 24.f,
            .trailLength = 1.2f,
            .trailStrength = .1f,
            .streakStrength = 1.2f,
            .fadeOutStart = .8f,
            .height = .05f,
            .color = {.55f, .4f, 1.f},
            .alpha = 1.f,
            .gain = 2.f,
        },
    .floorArcs =
        {
            .count = 30,
            .lagMin = 0.f,
            .lagMax = .7f,
            .sizeMin = .45f,
            .sizeMax = .85f,
            .sizeGrowth = 1.5f,
            .angleJitter = .6f,
            .frameRate = 30.f,
            .trailFade = .6f,
            .fadeOutStart = .75f,
            .height = .07f,
            .color = {.6f, .45f, 1.f},
            .alpha = .9f,
            .gain = 1.3f,
        },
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
    void DrawWaveFront(const glm::mat4& viewProjection, const Burst& burst) const;
    void DrawFloorArcs(const glm::mat4& viewProjection, const Burst& burst) const;
    float WaveRadius(float startRadius, float endRadius, float age) const;
    float Lifetime() const;

    BossFireSettings settings{BossEmField};
    GLuint forwardTexture{};
    GLuint reverseTexture{};
    GLuint lightningTexture{};
    GLint frameLocation{-1};
    GLint hotLocation{-1};
    GLint gainLocation{-1};
    GLint modeLocation{-1};
    GLint waveLocation{-1};
    GLint waveShapeLocation{-1};
    std::vector<Burst> bursts;
};
} // namespace aegis
