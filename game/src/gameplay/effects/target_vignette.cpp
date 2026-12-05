// 레이저에게 조준당하는 동안의 화면 가장자리 붉은 기운.
#include "target_vignette.h"
#include "drone/drone_behavior.h"
#include "gameplay/boss/midboss.h"
#include "gameplay/turret/fixed_turret.h"
#include <glm/geometric.hpp>
#include <glm/mat4x4.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

namespace aegis
{
namespace
{
// 경고 진행(0~1)을 비네트 세기로 바꾼다. 겨누기 시작하면 바로 startShare만큼 보인다.
float WarningStrength(float progress, const TargetVignetteSettings& settings)
{
    return settings.startShare + (1.f - settings.startShare) * std::clamp(progress, 0.f, 1.f);
}

bool AimsAtEye(const glm::vec3& aimPoint, const glm::vec3& eye, const TargetVignetteSettings& settings)
{
    const auto delta = aimPoint - eye;
    return glm::dot(delta, delta) <= settings.aimRadius * settings.aimRadius;
}
} // namespace

LaserTarget TurretLaserTarget(const combat::FixedTurret& turret, const glm::vec3& eye, float gameDeltaTime,
                              const TargetVignetteSettings& settings)
{
    // 경고 중 고정 조준점이 플레이어 눈 근처면 겨누는 중이고, 그 조준점으로 방금 쐈으면 번쩍인다.
    if (!turret.Armed() || !AimsAtEye(turret.AimPoint(), eye, settings))
        return {};
    LaserTarget target{};
    if (turret.Phase() == combat::TurretPhase::Warning)
        target.strength = WarningStrength(turret.WarningProgress(), settings);
    target.fired = std::min(turret.ShotAge(0), turret.ShotAge(1)) <= gameDeltaTime;
    return target;
}

LaserTarget DroneLaserTarget(const combat::DroneBehavior& drone, const glm::vec3& eye,
                             const TargetVignetteSettings& settings)
{
    // 드론 조준선은 경고 단계에만 보이고 플레이어 상체를 따라간다.
    if (drone.Phase() != combat::DronePhase::Warning || !AimsAtEye(drone.AimPoint(), eye, settings))
        return {};
    return {WarningStrength(drone.WarningProgress(), settings), false, false};
}

LaserTarget MidbossLaserTarget(const combat::Midboss& boss, const glm::vec3& eye,
                               const TargetVignetteSettings& settings)
{
    // 충전·발사 중 벽에 잘린 빔 중심선이 눈 근처를 지나면 겨누는 중이다.
    const auto phase = boss.Phase();
    const auto& beam = boss.Beam();
    if ((phase != combat::LaserPhase::Charging && phase != combat::LaserPhase::Firing) || beam.length <= 0.f)
        return {};
    const float along = std::clamp(glm::dot(eye - beam.origin, beam.direction), 0.f, beam.length);
    const auto delta = eye - (beam.origin + beam.direction * along);
    if (glm::dot(delta, delta) > settings.beamRadius * settings.beamRadius)
        return {};
    if (phase == combat::LaserPhase::Charging)
        return {WarningStrength(boss.ChargeProgress(), settings), false, false};
    return {1.f, false, true};
}

bool TargetVignetteView::Init(const std::filesystem::path& root, const TargetVignetteSettings& newSettings)
{
    Clear();
    settings = newSettings;
    // 화면 전체를 덮는 사각형(정규화 장치 좌표).
    const float vertices[] = {-1.f, -1.f, 1.f, -1.f, -1.f, 1.f, 1.f, 1.f};
    if (!InitPrimitive(root / "shaders/target_vignette.vert", root / "shaders/target_vignette.frag", "color",
                       vertices, sizeof(vertices), 2, 2 * sizeof(float)))
        return false;
    aspectLocation = glGetUniformLocation(program, "aspect");
    edgeLocation = glGetUniformLocation(program, "edge");
    if (aspectLocation < 0 || edgeLocation < 0)
    {
        Clear();
        return false;
    }
    return true;
}

void TargetVignetteView::Reset()
{
    level = pulse = beatTime = 0.f;
}

void TargetVignetteView::Update(float gameDeltaTime, const std::vector<LaserTarget>& lasers)
{
    if (!std::isfinite(gameDeltaTime) || gameDeltaTime <= 0.f)
        return;
    // 플레이어를 겨누는 레이저마다 세기를 모으고, 방금 쏜 것이 있으면 번쩍이며, 빔이 닿아 있으면 번쩍임을 유지한다.
    std::vector<float> strengths;
    bool fired = false, hold = false;
    for (const auto& laser : lasers)
    {
        if (laser.strength > 0.f)
            strengths.push_back(laser.strength);
        fired = fired || laser.fired;
        hold = hold || laser.hold;
    }
    std::sort(strengths.begin(), strengths.end(), std::greater<float>());
    float target = 0.f;
    for (std::size_t i = 0; i < strengths.size(); ++i)
        target += i == 0 ? strengths[i] : strengths[i] * settings.stackShare;
    target = std::min(target, settings.maxStack);
    // 조준당하는 동안 두근거림을 진행하고, 경고가 끝에 가까울수록 빨라진다.
    if (strengths.empty())
        beatTime = 0.f;
    else
    {
        const float progress = (strengths.front() - settings.startShare) / std::max(1.f - settings.startShare, 1e-4f);
        beatSpeed = 1.f + std::clamp(progress, 0.f, 1.f);
        beatTime += gameDeltaTime * beatSpeed;
    }

    if (level < target)
        level = std::min(target, level + settings.fadeInSpeed * gameDeltaTime);
    else
        level = std::max(target, level - settings.fadeOutSpeed * gameDeltaTime);
    if (fired)
        pulse = 1.f;
    else if (settings.pulseTime > 0.f)
        pulse = std::max(0.f, pulse - gameDeltaTime / settings.pulseTime);
    if (hold)
        pulse = std::max(pulse, settings.beamHoldPulse);
}

void TargetVignetteView::Draw(float aspect) const
{
    // 두근거림: 박자 시작에 가장 밝고 박자 사이에 beatDepth만큼 어두워진다.
    const float beat = .5f + .5f * std::cos(6.2831853f * settings.beatRate * beatTime);
    const float alpha = settings.maxAlpha * level * (1.f - settings.beatDepth * (1.f - beat)) + settings.pulseAlpha * pulse;
    if (!Ready() || alpha <= 0.f || aspect <= 0.f)
        return;
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    Begin();
    const glm::mat4 identity(1.f);
    glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(identity));
    glUniform4f(colorLocation, settings.color.r, settings.color.g, settings.color.b, std::min(alpha, 1.f));
    glUniform1f(aspectLocation, aspect);
    glUniform2f(edgeLocation, settings.edgeStart, settings.edgeEnd);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    End();
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

void TargetVignetteView::Clear()
{
    aspectLocation = edgeLocation = -1;
    level = pulse = beatTime = 0.f;
    PrimitiveView::Clear();
}
} // namespace aegis
