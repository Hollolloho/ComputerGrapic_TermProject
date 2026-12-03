#pragma once
#include "gameplay/rendering/primitive_view.h"
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <vector>

namespace aegis
{
// 드론이 쏠 때 총구에서 퍼지는 붉은 에너지 고리. 게임 시간으로 진행해 느린 시간에는 멈춘 듯 남는다.
class EnemyShotEffect : private PrimitiveView
{
public:
    bool Init(const std::filesystem::path& root);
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

    GLint fadeLocation{-1};
    std::vector<Ring> rings;
};
} // namespace aegis
