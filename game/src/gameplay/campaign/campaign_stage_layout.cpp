// 캠페인 순서대로 카메라, 적, 보장 권총과 출구 배치를 적는다.
#include "campaign_stage_layout.h"
#include "campaign_layout.generated.h"
#include "combat_map/combat_map_layout.generated.h"
#include <glm/trigonometric.hpp>

namespace aegis
{
namespace
{
using combat::TurretType;

const float PistolHeight = .12f;

// 입구와 내부 시험 복도
const CampaignStageLayout Entry{
    .cameraStart = campaign_asset::playerStart,
    .cameraRotYDegrees = campaign_asset::playerRotYDegrees,
    .cameraRotXDegrees = campaign_asset::playerRotXDegrees,
    .entryCombatCameraStart = {0.f, 0.f, 0.f},
    .patrolDrone = {{-.65f, 1.8f, -10.f}, 0.f, 1.f, -10.f},
};
const StageExitPlacement EntryGate{63003, 0.f, -.145f};

// 첫 복도
const CampaignStageLayout Corridor{
    .cameraStart = combat_map_asset::playerStart,
    // 순찰 끝에서 엄폐물 위로 무기까지 통과할 높이를 확보한다.
    .patrolDrone = {combat_map_asset::droneSpawn + glm::vec3(0.f, .4f, 0.f),
                    glm::radians(combat_map_asset::droneRotYDegrees), 1.f, -14.40f},
    .turrets = {{TurretType::SingleC, {-1.55f, 0.f, -15.9f}}},
    .pistols = {{-1.25f, PistolHeight, -3.4f}},
    .exit = {63000, 0.f, -18.145f},
};

// 사각방
const float InterlockDroneScale = .6f;
const float InterlockPatrolOffset = -1.f;
const CampaignStageLayout Interlock{
    .cameraStart = {0.f, 0.f, -19.2f},
    .patrolDrone = {{-3.3f, 2.6f, -24.f}, 0.f, InterlockDroneScale, -23.f},
    .extraDrones = {
        {{1.2f, 2.6f, -25.8f}, 0.f, InterlockDroneScale, InterlockPatrolOffset},
        {{4.2f, 2.6f, -25.f}, 0.f, InterlockDroneScale, -InterlockPatrolOffset},
        {{-1.5f, 2.6f, -22.5f}, 0.f, InterlockDroneScale, InterlockPatrolOffset},
    },
    // 각 사선의 첫 조준 시점을 엇갈리게 둔다.
    .turrets = {
        {TurretType::SingleC, {-4.65f, 0.f, -27.65f}, 0.f},
        {TurretType::SingleC, {4.65f, 0.f, -27.15f}, .65f},
        {TurretType::SingleC, {0.f, 0.f, -29.4f}, 1.3f},
        {TurretType::SingleC, {2.6f, 0.f, -25.5f}, .35f},
    },
    .midbossMount = {0.f, 4.7f, -27.7f},
    .midbossScale = .65f,
    .pistols = {
        {-2.55f, PistolHeight, -18.72f}, // 입구 왼쪽 엄폐
        {-4.3f, PistolHeight, -20.65f},  // 왼쪽 측면 엄폐
        {-3.45f, PistolHeight, -20.6f},
        {4.2f, PistolHeight, -20.4f},    // 오른쪽 측면 엄폐
    },
    .exit = {63001, 2.6f, -31.145f},
};

// 정비 복도
const auto& MaintenanceDrone = combat_map_asset::friendDrones[1];
const CampaignStageLayout Maintenance{
    .cameraStart = combat_map_asset::maintenanceStart,
    .patrolDrone = {MaintenanceDrone.position, glm::radians(MaintenanceDrone.rotYDegrees),
                    MaintenanceDrone.scale, MaintenanceDrone.position.z},
    .extraDrones = {
        {{3.8f, 2.3f, -37.1f}, 0.f, .8f, 0.f},
        {{8.9f, 2.3f, -43.2f}, 0.f, .8f, 0.f},
    },
    .turrets = {
        {TurretType::SingleC, {6.55f, 0.f, -46.25f}},
        {TurretType::SingleC, {9.f, 0.f, -46.25f}},
        {TurretType::Twin, {8.8f, 0.f, -38.7f}},
    },
    .pistols = {{2.1f, PistolHeight, -32.5f}, {2.9f, PistolHeight, -34.4f}},
    .exit = {63002, 7.8f, -48.345f},
};

// 코어실
const CampaignStageLayout Boss{
    .cameraStart = {7.8f, 0.f, -48.2f},
    // 호위 10기와 코어 유효타 10회에 20발, 예비로 4발을 둔다.
    .pistols = {
        {7.1f, PistolHeight, -49.15f}, {8.5f, PistolHeight, -49.15f},
        {7.1f, PistolHeight, -50.15f}, {8.5f, PistolHeight, -50.15f},
        {6.4f, PistolHeight, -51.f}, {9.15f, PistolHeight, -51.f},
    },
    .coreCenter = combat_map_asset::corePosition + glm::vec3(0.f, 3.15f, 0.f),
    .coreDroneScale = .65f,
    .coreDrones = {{
        {1.05f, 3.2f, -54.009942f}, {.425f, 4.f, -59.572442f}, {2.8625f, 4.7f, -63.509942f},
        {14.55f, 3.2f, -54.009942f}, {15.175f, 4.f, -58.884942f}, {12.55f, 4.7f, -63.759942f},
    }},
    .coreTurrets = {{
        {TurretType::Twin, {3.55f, 0.f, -61.884942f}},
        {TurretType::Twin, {12.675f, 0.f, -59.384942f}},
        {TurretType::SingleC, {2.3f, 0.f, -57.697442f}},
        {TurretType::SingleC, {13.925f, 0.f, -55.822442f}},
    }},
};

CampaignDoor CreateDoor(const StageExitPlacement& exit)
{
    return CampaignDoor(exit.id, exit.x, exit.z);
}
} // namespace

const CampaignStageLayout& GetCampaignStageLayout(CampaignStage stage)
{
    switch (stage)
    {
    case CampaignStage::Corridor: return Corridor;
    case CampaignStage::Interlock: return Interlock;
    case CampaignStage::Maintenance: return Maintenance;
    case CampaignStage::Boss: return Boss;
    default: return Entry;
    }
}

std::array<CampaignDoor, 4> CreateCampaignDoors()
{
    return {CreateDoor(Corridor.exit), CreateDoor(Interlock.exit),
            CreateDoor(Maintenance.exit), CreateDoor(EntryGate)};
}

} // namespace aegis
