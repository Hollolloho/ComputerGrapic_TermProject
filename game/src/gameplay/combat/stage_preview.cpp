#include "stage_preview.h"
#include "gameplay/campaign/campaign_stage_layout.h"

namespace aegis
{
void PlaceStageEnemies(combat::TurretEncounter& encounter, const CampaignStageLayout& layout)
{
    const auto& drone = layout.patrolDrone;
    encounter.SetDroneSpawn(drone.position, drone.rotationYRadians, drone.patrolEndZ);
    encounter.SetDroneScale(drone.scale);
    encounter.SetExtraDrones(layout.extraDrones);
    encounter.SetTurrets(layout.turrets);
    if (layout.midbossScale > 0.f)
        encounter.SetMidboss(layout.midbossMount, layout.midbossScale);
}

void StagePreview::Build(CampaignStage next)
{
    stage = next;
    active = true;
    if (IsCore())
    {
        core.Reset();
        core.HoldDormant();
        return;
    }
    encounter.ClearMidboss();
    encounter.SetDroneMode(true);
    PlaceStageEnemies(encounter, GetCampaignStageLayout(next));
    encounter.Reset();
    encounter.HoldDormant();
}
} // namespace aegis
