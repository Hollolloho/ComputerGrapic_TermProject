#include "muzzle_effect.h"
#include "loader/Texture.h"
#include <glm/geometric.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>

namespace aegis
{
namespace
{
// 섬광도 게임 시간으로 줄어든다. 정상 속도 구간(0.25초) 뒤에도 꼬리가 남아 느린 시간 속에서 사그라든다.
constexpr float FlashLifetime = .3f;
// 사격 직후 정상 속도 구간(ShotDuration 0.25초)보다 길어야 연기가 느린 시간 속에 남아 떠 있다.
constexpr float SmokeLifetime = .8f;
constexpr float FlashSizeScale = 1.15f;
constexpr float SmokeOpacity = .70f;
// 불꽃 PNG에서 흰 중심이 시작되는 가로 위치.
constexpr float FlashOriginU = 30.f / 256.f;
}

bool MuzzleEffect::Init(const std::filesystem::path& root)
{
    Clear();
    const float vertices[] = {-.5f, -.5f, .5f, -.5f, -.5f, .5f, .5f, .5f};
    if (!InitPrimitive(root / "shaders/muzzle_effect.vert", root / "shaders/muzzle_effect.frag",
                       "color", vertices, sizeof(vertices), 2, 2 * sizeof(float)))
    {
        return false;
    }

    // 연기 텍스처는 Kenney Particle Pack(CC0)의 밝기를 알파로 옮겨 사용한다.
    const auto dir = root / "asset/effects/muzzle";
    flashTexture = LoadPngTexture(dir / "flash-warm.png", false, GL_CLAMP_TO_EDGE);
    smokeTexture = LoadPngTexture(dir / "smoke.png", false, GL_CLAMP_TO_EDGE);
    if (!flashTexture || !smokeTexture)
    {
        Clear();
        return false;
    }
    return true;
}

void MuzzleEffect::Reset()
{
    flashRemaining = 0.f;
    smokeParticles.clear();
}

void MuzzleEffect::OnShot(const glm::vec3& muzzle, const glm::vec3& direction)
{
    flashRemaining = FlashLifetime;
    flashForward = glm::normalize(direction);
    flashOrigin = muzzle + flashForward * .017f;
    const glm::vec3 velocity = flashForward * .72f;
    smokeParticles.push_back({muzzle, velocity + glm::vec3(-.21f, .16f, .03f), .3f, 0.f});
    smokeParticles.push_back({muzzle, velocity + glm::vec3(.18f, .32f, -.14f), 1.9f, 0.f});
    smokeParticles.push_back({muzzle, velocity + glm::vec3(-.06f, .42f, .13f), 3.1f, 0.f});
    smokeParticles.push_back({muzzle, velocity + glm::vec3(.03f, .10f, 0.f), 4.4f, 0.f});
}

void MuzzleEffect::Update(float gameDeltaTime)
{
    if (!std::isfinite(gameDeltaTime) || gameDeltaTime <= 0.f)
        return;

    flashRemaining = std::max(0.f, flashRemaining - gameDeltaTime);
    for (SmokeParticle& particle : smokeParticles)
    {
        particle.position += particle.velocity * gameDeltaTime;
        particle.age += gameDeltaTime;
    }
    // 같은 수명인 연기가 생성 순서로 쌓이므로, 끝난 연기는 앞에서 한 번에 지운다.
    auto firstAlive = smokeParticles.begin();
    while (firstAlive != smokeParticles.end() && firstAlive->age >= SmokeLifetime)
        ++firstAlive;
    smokeParticles.erase(smokeParticles.begin(), firstAlive);
}

void MuzzleEffect::DrawFlash(const glm::mat4& projection, const glm::vec3& center, const glm::vec3& forward) const
{
    if (flashRemaining <= 0.f)
        return;

    // 원근 투영에서 총열이 화면에 향하는 각도로 섬광을 돌린다.
    const glm::vec2 projected = glm::vec2(center) * forward.z - glm::vec2(forward) * center.z;
    const float angle = std::atan2(projected.y, projected.x);
    const float life = flashRemaining / FlashLifetime;
    const float width = (.061f + .054f * life) * FlashSizeScale;
    const glm::vec2 size(width, width * .5f);
    const glm::vec2 axis(std::cos(angle), std::sin(angle));
    const auto spriteCenter = center + glm::vec3(axis * ((.5f - FlashOriginU) * width), 0.f);

    BeginSprites(flashTexture, GL_ONE);
    const float opacity = std::min(1.f, 1.45f * life);
    DrawSprite(projection, spriteCenter, size, angle, glm::vec4(1.f, 1.f, 1.f, opacity));
    EndSprites();
}

void MuzzleEffect::DrawWorld(const glm::mat4& projection, const glm::mat4& view, bool showFlash) const
{
    DrawSmoke(projection, view);
    if (showFlash)
        DrawFlash(projection, glm::vec3(view * glm::vec4(flashOrigin, 1.f)),
                  glm::vec3(view * glm::vec4(flashForward, 0.f)));
}

void MuzzleEffect::DrawSmoke(const glm::mat4& projection, const glm::mat4& view) const
{
    if (smokeParticles.empty())
        return;

    BeginSprites(smokeTexture, GL_ONE_MINUS_SRC_ALPHA);
    for (const auto& particle : smokeParticles)
    {
        const float progress = particle.age / SmokeLifetime;
        const float size = .030f + .117f * progress;
        const float opacity = SmokeOpacity * std::min(1.f, 10.f * progress) * (1.f - progress);
        const auto center = glm::vec3(view * glm::vec4(particle.position, 1.f));
        DrawSprite(projection, center, {size, .83f * size}, particle.angle + progress,
                   glm::vec4(.61f, .68f, .74f, opacity));
    }
    EndSprites();
}

void MuzzleEffect::BeginSprites(GLuint texture, GLenum blendDestination) const
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, blendDestination);
    glDepthMask(GL_FALSE);
    Begin();
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
}

void MuzzleEffect::EndSprites() const
{
    glBindTexture(GL_TEXTURE_2D, 0);
    End();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void MuzzleEffect::DrawSprite(const glm::mat4& projection, const glm::vec3& center, const glm::vec2& size, float angle,
                              const glm::vec4& color) const
{
    const auto model = glm::translate(glm::mat4(1), center);
    const auto rotation = glm::rotate(model, angle, glm::vec3(0, 0, 1));
    const auto transform = projection * glm::scale(rotation, glm::vec3(size, 1));
    glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
    glUniform4fv(colorLocation, 1, glm::value_ptr(color));
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void MuzzleEffect::Clear()
{
    glDeleteTextures(1, &flashTexture);
    glDeleteTextures(1, &smokeTexture);
    flashTexture = smokeTexture = 0;
    PrimitiveView::Clear();
    Reset();
}
} // namespace aegis
