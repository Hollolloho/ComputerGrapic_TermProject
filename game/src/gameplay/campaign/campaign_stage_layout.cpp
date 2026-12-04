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
using combat::EnemySlot;

const float PistolHeight = .12f;

// 입구와 내부 시험 복도(전투 없는 작전 준비 화면이라 권총을 두지 않는다)
const CampaignStageLayout Entry{
    .cameraStart = campaign_asset::playerStart,
    .cameraRotYDegrees = campaign_asset::playerRotYDegrees,
    .cameraRotXDegrees = campaign_asset::playerRotXDegrees,
    .entryCombatCameraStart = {0.f, 0.f, 0.f},
    .patrolDrone = {{-.65f, 1.8f, -10.f}, 0.f, 1.f, -10.f},
};
const StageExitPlacement EntryGate{63003, 0.f, -.145f};

// 첫 복도
// 최소컷: 드론 1 + 포탑 1 = 2발 → 1자루. 배치 2자루 = 처음 든 권총 + 드론.
// 입구에는 전투가 없어 첫 복도는 늘 처음 받은 4발짜리 권총으로 시작하므로 바닥 권총을 두지 않는다.
const CampaignStageLayout Corridor{
    .cameraStart = combat_map_asset::playerStart,
    // 순찰 끝에서 엄폐물 위로 무기까지 통과할 높이를 확보한다.
    .patrolDrone = {combat_map_asset::droneSpawn + glm::vec3(0.f, .4f, 0.f),
                    glm::radians(combat_map_asset::droneRotYDegrees), 1.f, -14.40f},
    .turrets = {{TurretType::SingleC, {-1.55f, 0.f, -15.9f}}},
    .pistolCarriers = {{EnemySlot::PatrolDrone, 0}},
    .clearShots = 2,
    .countsStartingPistol = true,
    .exit = {63000, 0.f, -18.145f},
};

// 사각방
// 최소컷: 드론 4 + 포탑 4 + E형 코어 6 = 14발 → 4자루. 배치 5자루 = 바닥 1 + 드론 2 + 포탑 2.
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
    .pistols = {{-2.55f, PistolHeight, -18.72f}}, // 입구 왼쪽 엄폐
    // 입구에 가까운 드론 둘과 앞줄 포탑 둘
    .pistolCarriers = {{EnemySlot::PatrolDrone, 0}, {EnemySlot::ExtraDrone, 2},
                       {EnemySlot::Turret, 3}, {EnemySlot::Turret, 0}},
    .clearShots = 14,
    .exit = {63001, 2.6f, -31.145f},
};

// 정비 복도
// 최소컷: 드론 3 + 포탑 3 = 6발 → 2자루. 배치 3자루 = 바닥 1 + 순찰 드론 + 쌍포신 포탑.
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
    .pistols = {{2.1f, PistolHeight, -32.5f}},
    .pistolCarriers = {{EnemySlot::PatrolDrone, 0}, {EnemySlot::Turret, 2}},
    .clearShots = 6,
    .exit = {63002, 7.8f, -48.345f},
};

// 코어실
const CampaignStageLayout Boss{
    .cameraStart = {7.8f, 0.f, -48.2f},
    // 코어를 부수면 호위기도 함께 쓰러지므로 코어 10발이 필수다. 권총을 얻으려면 지닌 호위기를 쏴야 해서
    // 최소컷: 코어 10 + 권총 지닌 호위기 2 = 12발 → 3자루. 배치 4자루 = 바닥 1 + 호위기 3.
    .pistols = {{7.1f, PistolHeight, -49.15f}},
    .pistolCarriers = {{EnemySlot::CoreDrone, 0}, {EnemySlot::CoreDrone, 3}, {EnemySlot::CoreTurret, 3}},
    .clearShots = 12,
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
