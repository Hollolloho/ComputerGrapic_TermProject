// 쌍포신 포탑의 포신 반동·열기 계산과 총구 화염·불꽃 그리기.
// 연출은 포탑이 기록한 포신별 발사 경과 시간(게임 시간)만으로 계산하므로 느린 시간에는 함께 느려진다.
#include "turret_fire_effect.h"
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
// 같은 포신의 불꽃은 매번 같은 모양으로 흩어진다. 0~1 값.
float SparkRandom(int barrel, int spark, int channel)
{
    const float seed = static_cast<float>(barrel * 97 + spark * 13 + channel * 7);
    const float value = std::sin(seed * 12.9898f) * 43758.5453f;
    return value - std::floor(value);
}

// 원근 투영에서 view 공간의 방향이 화면에 놓이는 각도. MuzzleEffect::DrawFlash와 같은 식이다.
float ScreenAngle(const glm::vec3& center, const glm::vec3& direction)
{
    const glm::vec2 projected = glm::vec2(center) * direction.z - glm::vec2(direction) * center.z;
    return std::atan2(projected.y, projected.x);
}
} // namespace

float TurretRecoil(const TurretFireSettings& settings, float shotAge)
{
    if (shotAge < settings.recoilKickTime)
        return shotAge / settings.recoilKickTime;
    const float back = (shotAge - settings.recoilKickTime) / settings.recoilReturnTime;
    return 1.f - glm::smoothstep(0.f, 1.f, back);
}

float TurretHeat(const TurretFireSettings& settings, float shotAge)
{
    const float cool = std::clamp(1.f - shotAge / settings.heatDuration, 0.f, 1.f);
    return cool * cool;
}

glm::mat4 RecoiledBarrel(const combat::FixedTurret& turret, int barrel, const TurretFireSettings& settings)
{
    const float distance = settings.recoilDistance * TurretRecoil(settings, turret.ShotAge(barrel));
    return glm::translate(turret.BarrelTransform(), glm::vec3(0, 0, -distance));
}

glm::vec3 RecoiledMuzzle(const combat::FixedTurret& turret, int barrel, const TurretFireSettings& settings)
{
    const float distance = settings.recoilDistance * TurretRecoil(settings, turret.ShotAge(barrel));
    const auto forward = glm::normalize(glm::vec3(turret.BarrelTransform()[2]));
    return turret.Muzzle(barrel) - forward * distance;
}

bool TurretFireEffect::Init(const std::filesystem::path& root, const TurretFireSettings& fireSettings)
{
    Clear();
    settings = fireSettings;
    const float vertices[] = {-.5f, -.5f, .5f, -.5f, -.5f, .5f, .5f, .5f};
    if (!InitPrimitive(root / "shaders/turret_fire_effect.vert", root / "shaders/turret_fire_effect.frag",
                       "color", vertices, sizeof(vertices), 2, 2 * sizeof(float)))
    {
        return false;
    }
    // 화염은 플레이어 총구 섬광과 같은 기존 텍스처를 쓰고, 불꽃은 셰이더로 그린다.
    proceduralLocation = glGetUniformLocation(program, "procedural");
    flameTexture = LoadPngTexture(root / settings.flameTexture, false, GL_CLAMP_TO_EDGE);
    if (!flameTexture || proceduralLocation < 0)
    {
        Clear();
        return false;
    }
    return true;
}

void TurretFireEffect::Draw(const glm::mat4& projection, const glm::mat4& view,
                            const combat::FixedTurret& turret) const
{
    if (!Ready() || !turret.Alive())
        return;

    const glm::mat4 barrelFrame = turret.BarrelTransform();
    const auto right = glm::normalize(glm::vec3(barrelFrame[0]));
    const auto up = glm::normalize(glm::vec3(barrelFrame[1]));
    const auto forward = glm::normalize(glm::vec3(barrelFrame[2]));
    const auto viewForward = glm::vec3(view * glm::vec4(forward, 0));

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    Begin();
    glActiveTexture(GL_TEXTURE0);
    for (int barrel = 0; barrel < 2; ++barrel)
    {
        const float age = turret.ShotAge(barrel);
        const auto muzzle = turret.Muzzle(barrel);

        if (age < settings.flameLifetime)
        {
            const float life = 1.f - age / settings.flameLifetime;
            const float grow = 1.f + settings.flameGrowth * (1.f - life);
            const glm::vec2 size(settings.flameLength * grow, settings.flameWidth * grow);
            // 화염은 밀려나는 포신 끝에 붙어 있고, 불꽃은 발사 순간의 총구에서 흩어진다.
            const auto tip = RecoiledMuzzle(turret, barrel, settings);
            const auto center = glm::vec3(view * glm::vec4(tip, 1));
            const float angle = ScreenAngle(center, viewForward);
            const glm::vec2 axis(std::cos(angle), std::sin(angle));
            glUniform1i(proceduralLocation, 0);
            glBindTexture(GL_TEXTURE_2D, flameTexture);
            DrawSprite(projection, center + glm::vec3(axis * ((.5f - settings.flameOriginU) * size.x), 0.f), size,
                       angle, glm::vec4(settings.flameColor, life));
        }

        if (age < settings.sparkLifetime)
        {
            const float progress = age / settings.sparkLifetime;
            glUniform1i(proceduralLocation, 1);
            for (int i = 0; i < settings.sparkCount; ++i)
            {
                const float side = (SparkRandom(barrel, i, 0) * 2.f - 1.f) * settings.sparkSpread;
                const float lift = (SparkRandom(barrel, i, 1) * 2.f - 1.f) * settings.sparkSpread;
                const float speed = settings.sparkSpeed *
                                    (1.f - settings.sparkSpeedVariance * SparkRandom(barrel, i, 2));
                const auto velocity = glm::normalize(forward + right * side + up * lift) * speed;
                const auto position = muzzle + velocity * age + glm::vec3(0, -.5f * settings.sparkGravity * age * age, 0);
                const auto moving = velocity + glm::vec3(0, -settings.sparkGravity * age, 0);
                const auto center = glm::vec3(view * glm::vec4(position, 1));
                const float angle = ScreenAngle(center, glm::vec3(view * glm::vec4(moving, 0)));
                const float size = settings.sparkSize * (1.f - settings.sparkShrink * progress);
                DrawSprite(projection, center, {settings.sparkStretch * size, size}, angle,
                           glm::vec4(settings.sparkColor, 1.f - progress));
            }
        }
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    End();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void TurretFireEffect::DrawSprite(const glm::mat4& projection, const glm::vec3& center, const glm::vec2& size,
                                  float angle, const glm::vec4& color) const
{
    const auto model = glm::translate(glm::mat4(1), center);
    const auto rotation = glm::rotate(model, angle, glm::vec3(0, 0, 1));
    const auto transform = projection * glm::scale(rotation, glm::vec3(size, 1));
    glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
    glUniform4fv(colorLocation, 1, glm::value_ptr(color));
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void TurretFireEffect::Clear()
{
    glDeleteTextures(1, &flameTexture);
    flameTexture = 0;
    proceduralLocation = -1;
    PrimitiveView::Clear();
}
} // namespace aegis
