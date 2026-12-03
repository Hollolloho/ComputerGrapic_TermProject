#pragma once
#include "gameplay/rendering/primitive_view.h"
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <vector>

namespace aegis
{
// 드론 사격 고리의 조절 값. 시간은 게임 시간(초)이다.
struct EnemyShotSettings
{
    float lifetime; // 고리가 사라질 때까지
    float startRadius;
    float endRadius;
    glm::vec3 color;
    // 고리 띠의 모양. 반지름 1인 사각형 안에서 비율로 준다.
    float bandCenter;
    float bandWidth;
    float hotCenter; // 안쪽 흰색으로 달아오른 가장자리
    float hotWidth;
    float hotMix;
};

// 드론 조준 레이저와 같은 붉은색으로 퍼지는 고리.
inline constexpr EnemyShotSettings DroneMuzzleRing{
    .lifetime = .25f,
    .startRadius = .03f,
    .endRadius = .35f,
    .color = {1.f, .13f, .085f},
    .bandCenter = .84f,
    .bandWidth = .14f,
    .hotCenter = .77f,
    .hotWidth = .06f,
    .hotMix = .85f,
};

// 드론이 쏠 때 총구에서 퍼지는 붉은 에너지 고리. 게임 시간으로 진행해 느린 시간에는 멈춘 듯 남는다.
class EnemyShotEffect : private PrimitiveView
{
public:
    bool Init(const std::filesystem::path& root, const EnemyShotSettings& settings = DroneMuzzleRing);
    void Reset();
    void OnDroneShot(const glm::vec3& muzzle, const glm::vec3& direction);
    void Update(float gameDeltaTime);
    void Draw(const glm::mat4& viewProjection) const;
    void Clear();

private:
    struct Ring
    {
        glm::vec3 center;
        glm::vec3 direction;
        float age;
    };

    EnemyShotSettings settings{DroneMuzzleRing};
    GLint fadeLocation{-1};
    GLint bandLocation{-1};
    GLint hotLocation{-1};
    std::vector<Ring> rings;
};
} // namespace aegis
