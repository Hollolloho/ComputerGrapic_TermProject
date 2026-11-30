#include "campaign_transition.h"
#include "campaign_layout.generated.h"
#include "gameplay/player/player_settings.h"
#include <algorithm>
#include <cmath>

namespace aegis
{
namespace
{
const float ApproachSeconds = 2.45f;
const float WalkSeconds = 2.10f;
const glm::vec3 Up(0.f, 1.f, 0.f);
const glm::vec3 TitleEye(-1.24f, 1.65f, 8.87f);
const glm::vec3 TitleDirection = glm::normalize(glm::vec3(-1.55f, .08f, -8.87f));
const glm::vec3 PrepEye = campaign_asset::playerStart + glm::vec3(0.f, player::EyeHeight, 0.f);
const glm::vec3 PrepDirection(0.f, 0.f, -1.f);
}

void CampaignTransition::BeginApproach()
{
    phase = Phase::Approach;
    progress = 0.f;
}

void CampaignTransition::BeginEntry(CampaignDoor& door)
{
    door.Unlock();
    door.Open();
    phase = Phase::Opening;
    progress = 0.f;
}

void CampaignTransition::Update(double seconds, CampaignDoor& door)
{
    if (!Active() || !std::isfinite(seconds) || seconds <= 0.0)
        return;

    const float dt = static_cast<float>(seconds);
    if (phase == Phase::Opening)
    {
        // 통로가 완전히 열린 뒤 카메라를 이동시킨다.
        if (door.Update(dt))
            phase = Phase::Walk;
        return;
    }

    progress = std::min(1.f, progress + dt / (phase == Phase::Approach ? ApproachSeconds : WalkSeconds));
    if (phase == Phase::Walk)
    {
        // 플레이어가 문에서 충분히 멀어진 후 뒤쪽 문을 닫는다.
        if (progress >= .80f && door.State() == DoorState::Open)
            door.Close();
        door.Update(dt);
    }
    if (progress >= 1.f)
        Clear();
}

PlayerView CampaignTransition::View(bool title, const PlayerView& corridorView) const
{
    const float t = glm::smoothstep(0.f, 1.f, progress);
    if (title)
        return {TitleEye, TitleDirection, Up};
    if (phase == Phase::Approach)
        return {glm::mix(TitleEye, PrepEye, t),
                glm::normalize(glm::mix(TitleDirection, PrepDirection, t)), Up};
    if (phase == Phase::Walk)
        return {glm::mix(PrepEye, corridorView.eye, t),
                glm::normalize(glm::mix(PrepDirection, corridorView.forward, t)),
                corridorView.up, corridorView.verticalFovDegrees};
    return {PrepEye, PrepDirection, Up};
}

float CampaignTransition::WeaponRaise() const
{
    return phase == Phase::Walk ? glm::smoothstep(.78f, 1.f, progress) : 0.f;
}

void CampaignTransition::Clear()
{
    phase = Phase::Idle;
    progress = 0.f;
}
} // namespace aegis
