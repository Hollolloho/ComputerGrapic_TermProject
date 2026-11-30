#pragma once

#include "campaign_door.h"
#include "gameplay/player/player_view.h"

namespace aegis
{
class CampaignTransition
{
public:
    void BeginApproach();
    void BeginEntry(CampaignDoor& door);
    void Update(double seconds, CampaignDoor& door);
    bool Active() const { return phase != Phase::Idle; }
    void Clear();
    float WeaponRaise() const;

    PlayerView View(bool title, const PlayerView& corridorView) const;

private:
    enum class Phase { Idle, Approach, Opening, Walk };
    Phase phase{Phase::Idle};
    float progress{};
};
} // namespace aegis
