// 보스 발사 순간의 전자기장 연출. 정·역방향으로 도는 두 고리가 퍼지며 사라지고 그 위에 방사형 번개가 터진다.
// 위치·방향·설정만 받으므로 다른 적의 발사에도 같은 클래스를 다른 설정으로 쓸 수 있다.
#include "boss_fire_effect.h"
#include "loader/Texture.h"
#include <glm/geometric.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>

namespace aegis
{
namespace
{
// 설정의 법선이 비어 있으면 발사 방향을 평면 법선으로 쓴다.
glm::vec3 PlaneNormal(const glm::vec3& configured, const glm::vec3& direction)
{
    const float length = glm::length(configured);
    return length > 1e-5f ? configured / length : direction;
}

// 법선에 수직인 평면의 두 축.
void PlaneAxes(const glm::vec3& normal, glm::vec3& side, glm::vec3& lift)
{
    const glm::vec3 basis = std::abs(normal.y) < .99f ? glm::vec3(0, 1, 0) : glm::vec3(1, 0, 0);
    side = glm::normalize(glm::cross(basis, normal));
    lift = glm::cross(normal, side);
}
} // namespace

bool BossFireEffect::Init(const std::filesystem::path& root, const BossFireSettings& newSettings)
{
    Clear();
    settings = newSettings;
    // 모든 층은 -1~1 사각형 하나에 텍스처를 입혀 그린다.
    const float vertices[] = {-1.f, -1.f, 1.f, -1.f, -1.f, 1.f, 1.f, 1.f};
    if (!InitPrimitive(root / "shaders/boss_fire_effect.vert", root / "shaders/boss_fire_effect.frag",
                       "color", vertices, sizeof(vertices), 2, 2 * sizeof(float)))
        return false;
    frameLocation = glGetUniformLocation(program, "frame");
    hotLocation = glGetUniformLocation(program, "hotMix");
    gainLocation = glGetUniformLocation(program, "maskGain");
    forwardTexture = LoadPngTexture(root / settings.forwardField.texture, false, GL_CLAMP_TO_EDGE);
    reverseTexture = LoadPngTexture(root / settings.reverseField.texture, false, GL_CLAMP_TO_EDGE);
    lightningTexture = LoadPngTexture(root / settings.lightningTexture, false, GL_CLAMP_TO_EDGE);
    if (frameLocation < 0 || hotLocation < 0 || gainLocation < 0 || !forwardTexture || !reverseTexture || !lightningTexture)
    {
        Clear();
        return false;
    }
    return true;
}

void BossFireEffect::Reset()
{
    bursts.clear();
}

void BossFireEffect::OnFire(const glm::vec3& muzzle, const glm::vec3& direction)
{
    const float length = glm::length(direction);
    if (length < 1e-5f)
        return;
    if (static_cast<int>(bursts.size()) >= settings.maxEffects)
        bursts.erase(bursts.begin());
    bursts.push_back({muzzle, direction / length, 0.f});
}

float BossFireEffect::Lifetime() const
{
    const float lightningEnd = settings.lightningBurstDelay * static_cast<float>(settings.lightningBursts - 1) +
                               settings.lightningLifetime;
    return std::max(settings.lifetime, lightningEnd);
}

void BossFireEffect::Update(float gameDeltaTime)
{
    if (!std::isfinite(gameDeltaTime) || gameDeltaTime <= 0.f)
        return;
    for (auto& burst : bursts)
        burst.age += gameDeltaTime;
    const float lifetime = Lifetime();
    std::erase_if(bursts, [lifetime](const Burst& burst) { return burst.age >= lifetime; });
}

void BossFireEffect::Draw(const glm::mat4& viewProjection) const
{
    if (!Ready() || bursts.empty())
        return;
    // 빛처럼 더해지게 그리고, 벽 뒤에서는 가려지되 깊이는 쓰지 않는다.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    Begin();
    glActiveTexture(GL_TEXTURE0);
    glUniform1f(hotLocation, settings.hotMix);
    for (const auto& burst : bursts)
    {
        DrawField(viewProjection, burst, settings.reverseField, reverseTexture);
        DrawField(viewProjection, burst, settings.forwardField, forwardTexture);
        DrawLightning(viewProjection, burst);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    End();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void BossFireEffect::DrawField(const glm::mat4& viewProjection, const Burst& burst, const BossFieldLayer& layer,
                               GLuint texture) const
{
    if (burst.age >= settings.lifetime)
        return;
    const float t = burst.age / settings.lifetime;
    // 처음에 빠르게 퍼지고 끝에서 느려지거나, 파동처럼 일정하게 퍼진다.
    const float ease = settings.easeOutSpread ? 1.f - (1.f - t) * (1.f - t) : t;
    const float radius = layer.startRadius + (layer.endRadius - layer.startRadius) * ease;
    const float fadeIn = settings.fadeInTime > 0.f ? std::min(burst.age / settings.fadeInTime, 1.f) : 1.f;
    const float angle = layer.phaseOffset + layer.spinSpeed * burst.age;
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform4f(frameLocation, 0.f, 0.f, 1.f, 1.f);
    glUniform1f(gainLocation, layer.gain);
    const glm::vec3 normal = PlaneNormal(settings.fieldNormal, burst.direction);
    DrawQuad(viewProjection, burst.center + normal * layer.forwardOffset, normal, radius, angle,
             glm::vec4(settings.color, layer.alpha * fadeIn * (1.f - t)));
}

void BossFireEffect::DrawLightning(const glm::mat4& viewProjection, const Burst& burst) const
{
    const glm::vec2 cell(1.f / static_cast<float>(settings.lightningColumns),
                         1.f / static_cast<float>(settings.lightningRows));
    glBindTexture(GL_TEXTURE_2D, lightningTexture);
    glUniform1f(gainLocation, settings.lightningGain);
    const glm::vec3 normal = PlaneNormal(settings.lightningNormal, burst.direction);
    glm::vec3 side, lift;
    PlaneAxes(normal, side, lift);
    for (int i = 0; i < settings.lightningBursts; ++i)
    {
        const float localAge = burst.age - settings.lightningBurstDelay * static_cast<float>(i);
        if (localAge < 0.f || localAge >= settings.lightningLifetime)
            continue;
        // 시트의 칸을 왼쪽 위부터 시간 순서대로 넘긴다.
        // LoadPngTexture가 행을 뒤집어 올리므로 PNG의 맨 윗줄이 텍스처 v의 맨 위에 놓인다.
        const int step = std::min(static_cast<int>(localAge / settings.lightningLifetime *
                                                   static_cast<float>(settings.lightningFrameCount)),
                                  settings.lightningFrameCount - 1);
        const int frame = settings.lightningFirstFrame + step;
        const float column = static_cast<float>(frame % settings.lightningColumns);
        const float row = static_cast<float>(settings.lightningRows - 1 - frame / settings.lightningColumns);
        glUniform4f(frameLocation, column * cell.x, row * cell.y, cell.x, cell.y);
        // 번개마다 평면 안에서 다른 방향으로 돌리고, 흩뿌릴 때는 그 방향으로 떨어뜨린다.
        const float turn = settings.lightningBurstTurn * static_cast<float>(i);
        const glm::vec3 scatter = (side * std::cos(turn) + lift * std::sin(turn)) * settings.lightningScatterRadius;
        DrawQuad(viewProjection,
                 burst.center + settings.lightningWorldOffset + normal * settings.lightningForwardOffset + scatter, normal,
                 settings.lightningRadius, turn, glm::vec4(settings.lightningColor, settings.lightningAlpha));
    }
}

void BossFireEffect::DrawQuad(const glm::mat4& viewProjection, const glm::vec3& center, const glm::vec3& normal,
                              float radius, float angle, const glm::vec4& color) const
{
    // 법선에 수직인 평면에 놓고, 그 평면 안에서 angle만큼 돌린다.
    glm::vec3 side, lift;
    PlaneAxes(normal, side, lift);
    const float c = std::cos(angle), s = std::sin(angle);
    const glm::vec3 right = side * c + lift * s;
    const glm::vec3 up = lift * c - side * s;
    const glm::mat4 model(glm::vec4(right * radius, 0), glm::vec4(up * radius, 0), glm::vec4(normal, 0),
                          glm::vec4(center, 1));
    const glm::mat4 transform = viewProjection * model;
    glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
    glUniform4fv(colorLocation, 1, glm::value_ptr(color));
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void BossFireEffect::Clear()
{
    bursts.clear();
    const GLuint textures[] = {forwardTexture, reverseTexture, lightningTexture};
    glDeleteTextures(3, textures);
    forwardTexture = reverseTexture = lightningTexture = 0;
    frameLocation = hotLocation = gainLocation = -1;
    PrimitiveView::Clear();
}
} // namespace aegis
