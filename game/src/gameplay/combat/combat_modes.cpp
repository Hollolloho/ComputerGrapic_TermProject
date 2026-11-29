// 전투 구역별 배치, 시점과 이동 충돌 범위를 설정한다.
#include "combat_scene.h"
#include "combat_map/combat_map_layout.generated.h"
#include "combat_map/corridor_layout.generated.h"
#include "combat_map/interlock_layout.h"
#include "combat_map/terminal_layout.generated.h"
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
    Reset();
}

void CombatScene::PrepareEntry()
{
    for (auto& door : campaignDoors)
        door.Reset();
    encounter.ClearMidboss();
    encounter.SetExtraDrones({});
    encounter.SetDroneScale(1);
    encounter.SetTurrets(combat::TurretType::SingleC, {});
    encounter.SetDroneSpawn({-0.65f, 1.8f, -10}, 0, -10.f);
    std::vector<combat::Collider> walls(corridor_asset::walls.begin(), corridor_asset::walls.end());
    walls.push_back(terminal_asset::collider);
    encounter.SetEnvironment(walls);
    encounter.SetExitDoors(10010, 10011, corridor_asset::doorTravel);
    encounter.SetDroneMode(true);
}

void CombatScene::BeginCombatMap()
{
    encounter.ClearMidboss();
    encounter.SetExtraDrones({});
    encounter.SetExitDoors(0, 0, 0);
    encounter.SetDroneMode(true);
}

void CombatScene::PrepareCorridor()
{
    BeginCombatMap();
    encounter.SetDroneScale(1);
    std::vector<combat::Collider> walls(combat_map_asset::walls.begin(), combat_map_asset::walls.end());
    walls.push_back(TerminalCollider());
    AddClosedDoors(walls);
    encounter.SetEnvironment(walls);
    // 순찰 끝의 엄폐물(Cover_A02) 위로 무기까지 통과할 높이를 확보한다.
    glm::vec3 droneStart = combat_map_asset::droneSpawn;
    droneStart.y += 0.4f;
    encounter.SetDroneSpawn(droneStart, glm::radians(combat_map_asset::droneRotYDegrees), -14.40f);
    encounter.SetTurrets(combat::TurretType::SingleC, {{-1.55f, 0, -15.9f}});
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
    const auto& positions = interlock_asset::drones;
    const float scale = interlock_asset::droneScale, patrol = interlock_asset::dronePatrolOffset;
    encounter.SetDroneSpawn(positions[0], 0, positions[0].z - patrol);
    encounter.SetDroneScale(scale);
    encounter.SetExtraDrones({{positions[1], 0, scale, patrol}, {positions[2], 0, scale, -patrol},
                              {positions[3], 0, scale, patrol}});
    // 왼쪽·오른쪽·후방 사선의 첫 조준 시점을 엇갈리게 둔다.
    encounter.SetTurrets({
        {combat::TurretType::SingleC, {-4.65f, 0, -27.65f}, 0.f},
        {combat::TurretType::SingleC, {4.65f, 0, -27.15f}, 0.65f},
        {combat::TurretType::SingleC, {0, 0, -29.4f}, 1.3f},
        {combat::TurretType::SingleC, {2.6f, 0, -25.5f}, 0.35f}
    });
    encounter.SetMidboss(interlock_asset::bossMount, interlock_asset::bossScale);
}

// 정비 복도 전체에서 드론 세 대와 단포신 두 대, 쌍포신 한 대를 함께 상대한다.
void CombatScene::PrepareMaintenance()
{
    BeginCombatMap();
    encounter.SetTurrets({
        {combat::TurretType::SingleC, {6.55f, 0, -46.25f}},
        {combat::TurretType::SingleC, {9.0f, 0, -46.25f}},
        {combat::TurretType::Twin, {8.8f, 0, -38.7f}}
    });

    std::vector<combat::Collider> walls(combat_map_asset::maintenanceWalls.begin(),
                                        combat_map_asset::maintenanceWalls.end());
    walls.push_back(TerminalCollider());
    AddClosedDoors(walls);
    encounter.SetEnvironment(walls);

    const auto& placement = combat_map_asset::friendDrones[1];
    encounter.SetDroneSpawn(placement.position, glm::radians(placement.rotYDegrees), placement.position.z);
    encounter.SetDroneScale(placement.scale);
    encounter.SetExtraDrones({
        {{3.8f, 2.3f, -37.1f}, 0.f, 0.8f},
        {{8.9f, 2.3f, -43.2f}, 0.f, 0.8f}
    });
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

void CombatScene::PlaceStagePistols()
{
    // 드롭 운과 이전 방의 잔탄에 관계없이 각 구역을 공략할 탄을 확보한다.
    const float floorHeight = 0.12f;
    switch (stage)
    {
    case CampaignStage::Entry:
        break;
    case CampaignStage::Corridor:
        activeBattle->PlacePistol({-1.25f, floorHeight, -3.4f});
        break;
    case CampaignStage::Interlock:
        for (const auto& point : interlock_asset::pistols)
            activeBattle->PlacePistol(point);
        break;
    case CampaignStage::Maintenance:
        activeBattle->PlacePistol({2.1f, floorHeight, -32.5f});
        activeBattle->PlacePistol({2.9f, floorHeight, -34.4f});
        break;
    case CampaignStage::Boss:
        // 호위 10기와 코어 유효타 10회에 20발, 예비로 4발을 둔다.
        activeBattle->PlacePistol({7.1f, floorHeight, -49.15f});
        activeBattle->PlacePistol({8.5f, floorHeight, -49.15f});
        activeBattle->PlacePistol({7.1f, floorHeight, -50.15f});
        activeBattle->PlacePistol({8.5f, floorHeight, -50.15f});
        activeBattle->PlacePistol({6.4f, floorHeight, -51.f});
        activeBattle->PlacePistol({9.15f, floorHeight, -51.f});
        break;
    }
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
    switch (stage)
    {
    case CampaignStage::Corridor:
        return combat_map_asset::playerStart;
    case CampaignStage::Interlock:
        return interlock_asset::playerStart;
    case CampaignStage::Maintenance:
        return combat_map_asset::maintenanceStart;
    case CampaignStage::Boss:
        return combat::CoreEncounter::PlayerRoot();
    default:
        return glm::vec3(0);
    }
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
    switch (stage)
    {
    case CampaignStage::Corridor:
        return 0;
    case CampaignStage::Interlock:
        return 1;
    case CampaignStage::Maintenance:
        return 2;
    default:
        return -1;
    }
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
