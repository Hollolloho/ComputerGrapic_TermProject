#pragma once

#include "campaign_door.h"
#include "campaign_flow.h"
#include "gameplay/core/core_encounter.h"
#include "gameplay/turret/turret_encounter.h"
#include <array>
#include <vector>

namespace aegis
{
struct PatrolDronePlacement
{
    glm::vec3 position{0.f};
    float rotationYRadians{};
    float scale{1.f};
    float patrolEndZ{};
};

struct StageExitPlacement
{
    combat::ObjectId id{};
    float x{};
    float z{};
};

struct CampaignStageLayout
{
    glm::vec3 cameraStart{0.f};
    float cameraRotYDegrees{};
    float cameraRotXDegrees{};
    // 입구에서 전투 객체를 준비할 때 쓰는 시험 복도 시점.
    glm::vec3 entryCombatCameraStart{0.f};

    PatrolDronePlacement patrolDrone;
    std::vector<combat::ExtraDronePlacement> extraDrones;
    std::vector<combat::TurretPlacement> turrets;
    glm::vec3 midbossMount{0.f};
    float midbossScale{};

    std::vector<glm::vec3> pistols;
    StageExitPlacement exit;

    glm::vec3 coreCenter{0.f};
    float coreDroneScale{};
    std::array<glm::vec3, combat::CoreEncounter::DroneCount> coreDrones{};
    std::array<combat::TurretPlacement, combat::CoreEncounter::TurretCount> coreTurrets{};
};

const CampaignStageLayout& GetCampaignStageLayout(CampaignStage stage);
std::array<CampaignDoor, 4> CreateCampaignDoors();

} // namespace aegis
