#include "enemy_shot_effect.h"
#include <glm/geometric.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>

namespace aegis
{
namespace
{
constexpr float RingLifetime = .25f;   // 게임 시간 기준 고리 수명
constexpr float RingStartRadius = .03f;
constexpr float RingEndRadius = .35f;
const glm::vec3 RingColor(1.f, .13f, .085f); // 드론 조준 레이저와 같은 붉은색
}

bool EnemyShotEffect::Init(const std::filesystem::path& root)
{
    Clear();
    // 고리는 사각형 하나에 그리고, 모양은 프래그먼트 셰이더에서 계산한다.
    const float vertices[] = {-1.f, -1.f, 1.f, -1.f, -1.f, 1.f, 1.f, 1.f};
    if (!InitPrimitive(root / "shaders/enemy_shot.vert", root / "shaders/enemy_shot.frag",
                       "ringColor", vertices, sizeof(vertices), 2, 2 * sizeof(float)))
        return false;
    fadeLocation = glGetUniformLocation(program, "fade");
    return fadeLocation >= 0;
}

void EnemyShotEffect::Reset()
{
    rings.clear();
}

void EnemyShotEffect::OnDroneShot(const glm::vec3& muzzle, const glm::vec3& direction)
{
    const float length = glm::length(direction);
    if (length < 1e-5f)
        return;
    rings.push_back({muzzle, direction / length, 0.f});
}

void EnemyShotEffect::Update(float gameDeltaTime)
{
    if (!std::isfinite(gameDeltaTime) || gameDeltaTime <= 0.f)
        return;
    for (auto& ring : rings)
        ring.age += gameDeltaTime;
    std::erase_if(rings, [](const Ring& ring) { return ring.age >= RingLifetime; });
}

void EnemyShotEffect::Draw(const glm::mat4& viewProjection) const
{
    if (rings.empty())
        return;
    // 빛처럼 더해지게 그리고, 벽 뒤에서는 가려지되 깊이는 쓰지 않는다.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    Begin();
    glUniform3fv(colorLocation, 1, glm::value_ptr(RingColor));
    for (const auto& ring : rings)
    {
        const float t = ring.age / RingLifetime;
        const float ease = 1.f - (1.f - t) * (1.f - t); // 처음에 빠르게 퍼지고 끝에서 느려진다.
        const float radius = RingStartRadius + (RingEndRadius - RingStartRadius) * ease;
        // 사격 방향에 수직인 평면에 고리를 놓는다.
        const glm::vec3 basis = std::abs(ring.direction.y) < .99f ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
        const glm::vec3 right = glm::normalize(glm::cross(basis, ring.direction));
        const glm::vec3 up = glm::cross(ring.direction, right);
        const glm::mat4 model(glm::vec4(right * radius, 0), glm::vec4(up * radius, 0),
                              glm::vec4(ring.direction, 0), glm::vec4(ring.center, 1));
        const glm::mat4 transform = viewProjection * model;
        glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
        glUniform1f(fadeLocation, 1.f - t);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }
    End();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void EnemyShotEffect::Clear()
{
    rings.clear();
    fadeLocation = -1;
    PrimitiveView::Clear();
}
} // namespace aegis
