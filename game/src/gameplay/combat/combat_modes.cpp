// 전투 구역별 배치, 시점과 이동 충돌 범위를 설정한다.
#include "combat_scene.h"
#include "combat_map/combat_map_layout.generated.h"
#include "combat_map/corridor_layout.generated.h"
#include "combat_map/interlock_layout.h"
#include "combat_map/terminal_layout.generated.h"
#include "gameplay/campaign/campaign_stage_fsm.h"
#include "gameplay/campaign/campaign_stage_layout.h"
#include <limits>

namespace aegis
{
namespace
{
std::vector<combat::Collider> CombatMapWalls()
{
    std::vector<combat::Collider> walls(combat_map_asset::playerWalls.begin(),
                                       combat_map_asset::playerWalls.end());
    for (auto& wall : walls)
        interlock_asset::MoveCover(wall);
    return walls;
}
} // namespace

CombatScene::CombatScene()
    : campaignDoors(CreateCampaignDoors())
{
}

combat::EncounterResult CombatScene::BattleResult() const
{
    return activeBattle->Result();
}

void CombatScene::LoadStage(CampaignStage nextStage)
{
    stage = nextStage;
    activeBattle = &encounter;
    switch (stage)
    {
    case CampaignStage::Entry:
        PrepareEntry();
        break;
    case CampaignStage::Corridor:
        PrepareCorridor();
        break;
    case CampaignStage::Interlock:
        PrepareInterlock();
        break;
    case CampaignStage::Maintenance:
        PrepareMaintenance();
        break;
    case CampaignStage::Boss:
        activeBattle = &core;
        PrepareCore();
        break;
    }

    if (activeBattle == &encounter)
    {
        const auto& layout = GetCampaignStageLayout(stage);
        const auto& drone = layout.patrolDrone;
        encounter.SetDroneSpawn(drone.position, drone.rotationYRadians, drone.patrolEndZ);
        encounter.SetDroneScale(drone.scale);
        encounter.SetExtraDrones(layout.extraDrones);
        encounter.SetTurrets(layout.turrets);
        if (layout.midbossScale > 0.f)
            encounter.SetMidboss(layout.midbossMount, layout.midbossScale);
    }
    // 이 구역에서 권총을 지닌 적. 무작위 드롭은 없고 이 적들만 쓰러질 때 떨어뜨린다.
    activeBattle->SetPistolCarriers(GetCampaignStageLayout(stage).pistolCarriers);
    Reset();
}

void CombatScene::PrepareEntry()
{
    for (auto& door : campaignDoors)
        door.Reset();
    encounter.ClearMidboss();
    std::vector<combat::Collider> walls(corridor_asset::walls.begin(), corridor_asset::walls.end());
    walls.push_back(terminal_asset::collider);
    encounter.SetEnvironment(walls);
    encounter.SetExitDoors(10010, 10011, corridor_asset::doorTravel);
    encounter.SetDroneMode(true);
}

void CombatScene::BeginCombatMap()
{
    encounter.ClearMidboss();
    encounter.SetExitDoors(0, 0, 0);
    encounter.SetDroneMode(true);
}

void CombatScene::PrepareCorridor()
{
    BeginCombatMap();
    std::vector<combat::Collider> walls(combat_map_asset::walls.begin(), combat_map_asset::walls.end());
    walls.push_back(TerminalCollider());
    AddClosedDoors(walls);
    encounter.SetEnvironment(walls);
}

void CombatScene::PrepareInterlock()
{
    BeginCombatMap();

    std::vector<combat::Collider> walls;
    for (auto wall : combat_map_asset::playerWalls)
    {
        interlock_asset::MoveCover(wall);
        if (wall.minimum.z <= interlock_asset::entranceZ && wall.maximum.z >= interlock_asset::exitZ)
            walls.push_back(wall);
    }
    walls.push_back(TerminalCollider());
    AddClosedDoors(walls);
    encounter.SetEnvironment(walls);
}

void CombatScene::PrepareMaintenance()
{
    BeginCombatMap();
    std::vector<combat::Collider> walls(combat_map_asset::maintenanceWalls.begin(),
                                      combat_map_asset::maintenanceWalls.end());
    walls.push_back(TerminalCollider());
    AddClosedDoors(walls);
    encounter.SetEnvironment(walls);
}

void CombatScene::SetDroneMode(bool enabled)
{
    if (!enabled) encounter.SetExtraDrones({});
    encounter.SetDroneMode(enabled);
    Reset();
}

void CombatScene::SetBossMode(bool enabled)
{
    encounter.ClearMidboss();
    encounter.SetExtraDrones({});
    activeBattle = &encounter;
    if (enabled)
    {
        activeBattle = &boss;
        stage = CampaignStage::Entry;
    }
    Reset();
}

void CombatScene::PrepareCore()
{
    encounter.ClearMidboss();
    encounter.SetExtraDrones({});
    const auto playerWalls = CombatMapWalls();
    auto shotWalls = playerWalls;
    AddClosedDoors(shotWalls);
    core.SetEnvironment(shotWalls, playerWalls);
}

void CombatScene::PrepareDoorsFor(CampaignStage target)
{
    for (auto& door : campaignDoors)
        door.Reset();
    // FSM 상태표 순서상 target보다 앞선 스테이지의 출구는 이미 지나온 문이다.
    for (const auto& state : CampaignStageTable)
    {
        if (state.stage == target)
            break;
        const auto exitId = GetCampaignStageLayout(state.stage).exit.id;
        for (auto& door : campaignDoors)
        {
            if (exitId != 0 && door.Collider().id == exitId)
                door.SetOpen();
        }
    }
}

void CombatScene::PlaceStagePistols()
{
    // 드롭 운과 이전 방의 잔탄에 관계없이 각 구역을 공략할 탄을 확보한다.
    const auto& layout = GetCampaignStageLayout(stage);
    for (const auto& position : layout.pistols)
        activeBattle->PlacePistol(position);
}

glm::vec3 CombatScene::CameraRoot() const
{
    if (IsBossMode())
    {
        if (bossCovered)
        {
            return combat::BossEncounter::CoverRoot();
        }
        return combat::BossEncounter::FiringRoot();
    }
    const auto& layout = GetCampaignStageLayout(stage);
    if (stage == CampaignStage::Entry)
        return layout.entryCombatCameraStart;
    return layout.cameraStart;
}

bool CombatScene::SetPlayerView(const PlayerView& view)
{
    if (analysis.Active() || DeathStarted())
    {
        return false;
    }
    if (!externalView.Set(view))
    {
        return false;
    }
    lookHeld = false;
    return true;
}

PlayerView CombatScene::CurrentPlayerView() const
{
    const PlayerView fallback{camera.EyePosition(), camera.ViewDirection(), {0, 1, 0}};
    return externalView.Selected(fallback);
}

void CombatScene::ToggleBossCover()
{
    bossCovered = !bossCovered;
    const auto target = bossCovered ? CameraRoot() + glm::vec3(0, player::EyeHeight, -1) : boss.CoreCenter();
    const auto d = glm::normalize(target - (CameraRoot() + glm::vec3(0, player::EyeHeight, 0)));
    rotY = glm::degrees(std::atan2(-d.x, -d.z));
    rotX = glm::degrees(std::asin(d.y));
    camera.SetPose(CameraRoot(), rotY, rotX);
    lookHeld = false;
}

std::vector<combat::Collider> CombatScene::PlayerObstacles() const
{
    if (IsCoreMode())
    {
        auto walls = core.PlayerObstacles();
        AddClosedDoors(walls);
        return walls;
    }
    if (IsBossMode())
    {
        std::vector<combat::Collider> walls(boss_asset::walls.begin(), boss_asset::walls.end());
        glm::vec3 low(std::numeric_limits<float>::max()), high(std::numeric_limits<float>::lowest());
        for (int i = 0; i < boss_asset::partCount; ++i)
        {
            const auto& part = boss_asset::parts[i];
            for (int corner = 0; corner < 8; ++corner)
            {
                const auto point =
                    glm::vec3(boss.Pose().parts[i] * glm::vec4(corner & 1 ? part.high.x : part.low.x,
                                                               corner & 2 ? part.high.y : part.low.y,
                                                               corner & 4 ? part.high.z : part.low.z, 1));
                low = glm::min(low, point);
                high = glm::max(high, point);
            }
        }
        walls.push_back({29000, combat::HitKind::Armor, low, high});
        return walls;
    }
    if (stage != CampaignStage::Entry)
    {
        auto walls = CombatMapWalls();
        walls.push_back(TerminalCollider());
        for (const auto& turret : encounter.Turrets())
        {
            if (!turret.Alive()) continue;
            auto body = turret.Body();
            body.kind = combat::HitKind::Armor;
            walls.push_back(body);
        }
        AddClosedDoors(walls);
        return walls;
    }
    return encounter.Colliders();
}

int CombatScene::ExitIndex() const
{
    const auto exitId = GetCampaignStageLayout(stage).exit.id;
    if (exitId == 0)
        return -1;
    for (std::size_t i = 0; i < campaignDoors.size(); ++i)
    {
        if (campaignDoors[i].Collider().id == exitId)
            return static_cast<int>(i);
    }
    return -1;
}

const CampaignDoor* CombatScene::ActiveExit() const
{
    const int index = ExitIndex();
    return index < 0 ? nullptr : &campaignDoors[index];
}

CampaignDoor* CombatScene::ActiveExit()
{
    const int index = ExitIndex();
    return index < 0 ? nullptr : &campaignDoors[index];
}

void CombatScene::AddClosedDoors(std::vector<combat::Collider>& walls) const
{
    for (const auto& door : campaignDoors)
    {
        const auto box = door.Collider();
        if (box.enabled)
            walls.push_back(box);
    }
}

bool CombatScene::PassedCampaignExit() const
{
    const auto* door = ActiveExit();
    return door && door->Passed(PlayerEye());
}

void CombatScene::CarryPlayer(int health, const combat::WeaponInventory& inventory, const PlayerView& view)
{
    activeBattle->CarryPlayer(health, inventory);
    feedback.Reset(health, inventory.Breaks());
    // 다음 방의 전투만 초기화하고 시점과 장비는 현재 상태를 넘긴다.
    SetPlayerView(view);
}

} // namespace aegis
