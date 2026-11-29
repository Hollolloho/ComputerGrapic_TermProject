// 전투 장면에서 사격, 무기 획득과 분석 단말 상호작용을 처리한다.
#include "combat_scene.h"
#include "combat_map/interlock_layout.h"
#include "combat_map/terminal_layout.generated.h"

namespace aegis
{
bool CombatScene::Fire(const glm::vec3& direction)
{
    if (!time.CanFire())
    {
        return false;
    }
    const glm::vec3 startPosition = PlayerEye();
    if (!activeBattle->Fire(startPosition, direction))
    {
        return false;
    }

    time.RequestShot();
    weapon.OnShot();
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

bool CombatScene::Interact(const glm::vec3& direction)
{
    if (ExitTarget(direction))
        return ActiveExit()->Open();
    if (TerminalTarget(direction))
    {
        return analysis.Open(CanAnalyze(), TerminalCollider(), PlayerEye(), direction, encounter.Colliders());
    }
    return activeBattle->Interact(PlayerEye(), direction);
}

glm::vec3 CombatScene::TerminalPosition() const
{
    if (interlockMode)
        return interlock_asset::terminal;
    if (maintenanceMode)
    {
        return combat_map_asset::maintenanceTerminal;
    }
    return combatMapMode ? combat_map_asset::terminal : terminal_asset::position;
}

combat::Collider CombatScene::TerminalCollider() const
{
    auto box = terminal_asset::collider;
    const auto offset = TerminalPosition() - terminal_asset::position;
    box.minimum += offset;
    box.maximum += offset;
    return box;
}

bool CombatScene::TerminalTarget() const
{
    return TerminalTarget(PlayerForward());
}

bool CombatScene::TerminalTarget(const glm::vec3& direction) const
{
    if (!corridorMode || IsBossMode() || IsCoreMode())
    {
        return false;
    }
    return analysis.IsFirstTarget(
        TerminalCollider(), PlayerEye(), direction, encounter.Colliders(),
        Inventory().InteractionDistance(PlayerEye(), direction, encounter.Colliders()));
}

combat::WeaponInteraction CombatScene::InteractionHint() const
{
    if (TerminalTarget())
    {
        return combat::WeaponInteraction::None;
    }
    return activeBattle->InteractionHint(PlayerEye(), PlayerForward());
}

} // namespace aegis
