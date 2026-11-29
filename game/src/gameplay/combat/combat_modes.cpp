// 전투 구역별 배치, 시점과 이동 충돌 범위를 설정한다.
#include "combat_scene.h"
#include "combat_map/corridor_layout.generated.h"
#include "combat_map/interlock_layout.h"
#include "combat_map/terminal_layout.generated.h"
#include <limits>

namespace aegis
{
combat::EncounterResult CombatScene::BattleResult() const
{
    return activeBattle->Result();
}

void CombatScene::SetCorridorMode(bool enabled)
{
    activeBattle = &encounter;
    for (auto& door : campaignDoors)
        door.Reset();
    combatMapMode = false;
    interlockMode = false;
    maintenanceMode = false;
    encounter.ClearMidboss();
    encounter.SetExtraDrones({});
    encounter.SetDroneScale(1);
    encounter.SetTurrets(combat::TurretType::SingleC, {});
    encounter.SetDroneSpawn({-0.65f, 1.8f, -10}, 0, -10.f);
    corridorMode = enabled;
    std::vector<combat::Collider> walls;
    if (enabled)
    {
        walls.assign(corridor_asset::walls.begin(), corridor_asset::walls.end());
        walls.push_back(terminal_asset::collider);
    }
    encounter.SetEnvironment(walls);
    encounter.SetExitDoors(enabled ? 10010 : 0, enabled ? 10011 : 0,
                           enabled ? corridor_asset::doorTravel : 0);
    encounter.SetDroneMode(enabled);
    Reset();
}

void CombatScene::BeginCombatMap()
{
    activeBattle = &encounter;
    combatMapMode = true;
    corridorMode = true;
    interlockMode = false;
    maintenanceMode = false;
    encounter.ClearMidboss();
    encounter.SetExtraDrones({});
    encounter.SetExitDoors(0, 0, 0);
    encounter.SetDroneMode(true);
}

void CombatScene::SetCombatMapMode(bool enabled)
{
    if (!enabled)
    {
        SetCorridorMode(true);
        return;
    }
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
    Reset();
}

void CombatScene::SetInterlockMode()
{
    BeginCombatMap();
    interlockMode = true;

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
    Reset();
}

// 정비 복도 전체에서 드론 세 대와 단포신 두 대, 쌍포신 한 대를 함께 상대한다.
void CombatScene::SetMaintenanceMode()
{
    BeginCombatMap();
    maintenanceMode = true;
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
    Reset();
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
        combatMapMode = false;
        interlockMode = false;
        maintenanceMode = false;
    }
    Reset();
}

void CombatScene::SetCoreMode()
{
    encounter.ClearMidboss();
    encounter.SetExtraDrones({});
    activeBattle = &core;
    interlockMode = false;
    maintenanceMode = false;
    combatMapMode = corridorMode = true;
    Reset();
}

void CombatScene::PlaceStagePistols()
{
    if (!combatMapMode)
        return;

    // 드롭 운과 이전 방의 잔탄에 관계없이 각 구역을 공략할 탄을 확보한다.
    const float floorHeight = 0.12f;
    if (IsCoreMode())
    {
        // 호위 10기와 코어 유효타 10회에 20발, 예비로 4발을 둔다.
        activeBattle->PlacePistol({7.1f, floorHeight, -49.15f});
        activeBattle->PlacePistol({8.5f, floorHeight, -49.15f});
        activeBattle->PlacePistol({7.1f, floorHeight, -50.15f});
        activeBattle->PlacePistol({8.5f, floorHeight, -50.15f});
        activeBattle->PlacePistol({6.4f, floorHeight, -51.f});
        activeBattle->PlacePistol({9.15f, floorHeight, -51.f});
    }
    else if (maintenanceMode)
    {
        activeBattle->PlacePistol({2.1f, floorHeight, -32.5f});
        activeBattle->PlacePistol({2.9f, floorHeight, -34.4f});
    }
    else if (interlockMode)
    {
        for (const auto& point : interlock_asset::pistols)
            activeBattle->PlacePistol(point);
    }
    else
    {
        activeBattle->PlacePistol({-1.25f, floorHeight, -3.4f});
    }
}

glm::vec3 CombatScene::CameraRoot() const
{
    if (IsCoreMode()) return combat::CoreEncounter::PlayerRoot();
    if (IsBossMode())
    {
        if (bossCovered)
        {
            return combat::BossEncounter::CoverRoot();
        }
        return combat::BossEncounter::FiringRoot();
    }
    if (interlockMode)
    {
        return interlock_asset::playerStart;
    }
    if (maintenanceMode)
    {
        return combat_map_asset::maintenanceStart;
    }
    if (combatMapMode)
    {
        return combat_map_asset::playerStart;
    }
    return glm::vec3(0);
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
    if (combatMapMode)
    {
        std::vector<combat::Collider> walls(combat_map_asset::playerWalls.begin(),
                                            combat_map_asset::playerWalls.end());
        for (auto& wall : walls)
            interlock_asset::MoveCover(wall);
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
    if (!combatMapMode || IsCoreMode())
        return -1;
    if (maintenanceMode)
        return 2;
    if (interlockMode)
        return 1;
    return 0;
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
