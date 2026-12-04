// 전투 장면에서 사격, 무기 획득과 분석 단말 상호작용을 처리한다.
#include "combat_scene.h"
#include "combat_map/combat_map_layout.generated.h"
#include "combat_map/interlock_layout.h"
#include "combat_map/terminal_layout.generated.h"

namespace aegis
{
ShotPath CombatScene::AimShot(const glm::vec3& direction) const
{
    const auto player = CurrentPlayerView();
    ShotPath path{};
    path.eye = player.eye;
    path.muzzle = combatView.MuzzleWorld(player);
    const auto forward = glm::normalize(direction);
    path.target = path.eye + forward * (combat::PlayerBulletSpeed * combat::BulletLifetime);

    combat::Hit hit;
    if (activeBattle->FindShotHit(path.eye, path.target, hit))
        path.target = hit.position;

    // 포구가 벽 안이나 벽 뒤에 있으면 그 자리에서 탄을 만들 수 없다.
    if (activeBattle->FindShotHit(path.eye, path.muzzle, hit))
    {
        path.muzzleEnd = hit.position;
        return path;
    }

    // 조준점이 포구보다 가까울 때 역방향 발사를 막는다.
    path.canSpawn = glm::dot(path.target - path.muzzle, forward) > 0.001f;
    path.muzzleEnd = path.target;
    return path;
}

ShotPath CombatScene::BuildShotDebug(const glm::vec3& direction) const
{
    ShotPath path = AimShot(direction);

    if (!path.canSpawn)
        return path;

    combat::Hit hit;
    if (activeBattle->FindShotHit(path.muzzle, path.target, hit))
        path.muzzleEnd = hit.position;

    return path;
}

bool CombatScene::CanFire() const
{
    return time.CanFire() && Inventory().Armed() && activeBattle->CanFire();
}

bool CombatScene::Fire(const glm::vec3& direction)
{
    if (!CanFire())
    {
        return false;
    }
    const auto path = AimShot(direction);
    const auto shotDirection = path.target - path.muzzle;
    if (!path.canSpawn || !activeBattle->Fire(path.muzzle, shotDirection))
    {
        return false;
    }

    time.RequestShot();
    combatView.OnShot(path.muzzle, shotDirection);
    PushSound(audio::SoundId::PlayerShot);
    return true;
}

const combat::WeaponInventory& CombatScene::Inventory() const
{
    return activeBattle->Inventory();
}

bool CombatScene::ExitTarget(const glm::vec3& direction) const
{
    const auto* door = ActiveExit();
    const auto eye = PlayerEye();
    if (!door || door->State() == DoorState::Open || !door->IsInFront(eye))
        return false;

    combat::Hit hit;
    return combat::FindFirstHit(eye, eye + direction * 2.5f, PlayerObstacles(), hit) &&
           hit.objectId == door->Collider().id;
}

CombatScene::Interaction CombatScene::FindInteraction(const glm::vec3& direction) const
{
    if (DeathStarted() || BattleResult() == combat::EncounterResult::Failed)
        return Interaction::None;

    if (ExitTarget(direction))
    {
        const auto state = ActiveExit()->State();
        if (state == DoorState::Locked)
            return Interaction::DoorLocked;
        if (state == DoorState::Closed)
            return Interaction::OpenDoor;
        return Interaction::None;
    }
    if (TerminalTarget(direction))
        return CanAnalyze() ? Interaction::Analyze : Interaction::TerminalLocked;
    if (activeBattle->InteractionHint(PlayerEye(), direction) == combat::WeaponInteraction::Pickup)
        return Interaction::PickUpWeapon;
    return Interaction::None;
}

bool CombatScene::Interact(const glm::vec3& direction)
{
    switch (FindInteraction(direction))
    {
    case Interaction::OpenDoor:
        return ActiveExit()->Open();
    case Interaction::Analyze:
        return analysis.Open();
    case Interaction::PickUpWeapon:
        if (!activeBattle->Interact(PlayerEye(), direction))
            return false;
        PushSound(audio::SoundId::WeaponPickup);
        return true;
    case Interaction::DoorLocked:
    case Interaction::TerminalLocked:
        PushSound(audio::SoundId::Warning);
        return false;
    default:
        return false;
    }
}

glm::vec3 CombatScene::TerminalPosition() const
{
    switch (stage)
    {
    case CampaignStage::Interlock:
        return interlock_asset::terminal;
    case CampaignStage::Maintenance:
        return combat_map_asset::maintenanceTerminal;
    case CampaignStage::Corridor:
        return combat_map_asset::terminal;
    default:
        return terminal_asset::position;
    }
}

combat::Collider CombatScene::TerminalCollider() const
{
    auto box = terminal_asset::collider;
    const auto offset = TerminalPosition() - terminal_asset::position;
    box.minimum += offset;
    box.maximum += offset;
    return box;
}

bool CombatScene::TerminalTarget(const glm::vec3& direction) const
{
    if (!IsCorridorMode())
    {
        return false;
    }
    return analysis.IsFirstTarget(
        TerminalCollider(), PlayerEye(), direction, encounter.Colliders(),
        Inventory().InteractionDistance(PlayerEye(), direction, encounter.Colliders()));
}

} // namespace aegis
