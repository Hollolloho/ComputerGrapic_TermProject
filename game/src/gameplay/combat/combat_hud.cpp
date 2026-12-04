#include "combat_scene.h"

#include <string>

namespace aegis
{
std::wstring CombatScene::TimeStatus() const
{
    if (DeathStarted())
    {
        return L"세계 시간 0%";
    }
    const auto current = std::to_wstring(static_cast<int>(time.Scale() * 100 + 0.5));
    return L"세계 시간 " + current + L"%" + (time.ShotRemaining() > 0 ? L" · 사격 진행" : L"");
}

std::string CombatScene::TimeDebug() const
{
    return std::string(" | TimeBase: ") +
           std::to_string(PreviewTimeScale()) +
           " | TimeScale: " + std::to_string(DeathStarted() ? 0.0 : time.Scale()) +
           " | ShotWindow: " + std::to_string(time.ShotRemaining()) + " | DeathFX: " +
           (DeathPlaying()   ? "PLAYING"
            : DeathStarted() ? "DONE"
                             : "OFF") +
           " | Debris: " + std::to_string(destruction.Bursts()) +
           " | TimeMode: AUTO";
}

void CombatScene::PopulateHud(UiPage& page) const
{
    page.timeStatus.clear();
    const auto& inventory = Inventory();
    const auto result = BattleResult();
    page.health = PlayerHealth();
    page.status = L"무기 없음\n권총 회수 필요";
    if (inventory.Armed())
    {
        page.status = L"CW-01C  " + std::to_wstring(inventory.Rounds()) + L" / " +
                      std::to_wstring(inventory.Capacity()) + L"\n";
        if (DeathStarted() || result != combat::EncounterResult::Running)
            page.status += L"사격 중지";
        else if (CanFire())
            page.status += L"사격 가능";
        else
            page.status += L"사격 대기";
    }
    page.footer = inventory.Armed() ? L"G 내려놓기 · Esc 메뉴" : L"Esc 메뉴";
    page.counters.clear();
    page.prompt.clear();
    page.warning.clear();
    if (IsCoreMode())
    {
        page.counters = L"코어 " + std::to_wstring(core.CoreHealth()) +
                       L" / 100\n호위 " +
                       std::to_wstring(core.RemainingEnemies() - (core.CoreAlive() ? 1 : 0)) + L" / " +
                       std::to_wstring(core.Drones().size() + core.Turrets().size());
    }
    else if (activeBattle == &encounter)
    {
        page.counters = L"남은 적 " + std::to_wstring(encounter.RemainingEnemies()) + L" / " +
                       std::to_wstring(encounter.EnemyCount());
    }
    else if (IsBossMode())
    {
        page.counters = L"코어 유효타 " + std::to_wstring(boss.CoreHits()) + L" / 3";
    }
    if (cheat)
        page.counters += L"\n치트: 무적·무한 탄약 (F9)";
    page.danger = page.health <= 25;
    if (result == combat::EncounterResult::Securing)
    {
        page.warning = L"적탄 " + std::to_wstring(activeBattle->EnemyFlights().size()) + L"발 잔류 · 엄폐 유지";
        page.body = L"남은 적탄 " +
                    std::to_wstring(activeBattle->EnemyFlights().size()) +
                    L"발 · 정리 후 진행 가능";
        page.danger = true;
    }
    else if (result == combat::EncounterResult::Cleared)
    {
        if (IsCoreMode())
            page.warning = L"중앙 AI 코어 파괴";
        else if (ActiveExit() && ActiveExit()->State() == DoorState::Opening)
            page.warning = L"출구 문 개방 중";
        else
            page.warning = L"구역 안전 확보";
    }
    else if (IsCoreMode())
    {
        const auto phase = core.Phase();
        page.warning = phase == combat::MagneticPhase::Warning
                           ? L"자기장 예고 · 엄폐물 뒤로"
                       : phase == combat::MagneticPhase::Pulse
                           ? L"자기장 방출 · 엄폐 유지"
                           : L"";
        page.danger = page.danger || phase == combat::MagneticPhase::Warning ||
                      phase == combat::MagneticPhase::Pulse;
    }
    else if (IsBossMode())
    {
        switch (boss.Phase())
        {
        case combat::BossPhase::Warning:
            page.warning = bossCovered ? L"보스 조준 · 엄폐 유지" : L"보스 조준 · B 엄폐";
            page.danger = true;
            break;
        case combat::BossPhase::Attack:
            page.warning = L"보스 사격 · 엄폐 유지";
            page.danger = true;
            break;
        case combat::BossPhase::Opening:
            page.warning = L"장갑 개방 중";
            break;
        case combat::BossPhase::Exposed:
            page.warning = bossCovered ? L"코어 노출 · B 사격 위치" : L"코어 노출 · 사격 가능";
            break;
        case combat::BossPhase::Closing:
            page.warning = L"장갑 폐쇄 중 · 피해 차단";
            break;
        default:
            page.warning = L"장갑 닫힘";
            break;
        }
        if (!HasExternalPlayerView())
            page.footer = bossCovered ? L"B 사격 위치 · Esc 메뉴" : L"B 엄폐 · Esc 메뉴";
    }
    else
    {
        switch (encounter.Phase())
        {
        case combat::TurretPhase::Warning:
            page.warning = L"드론 조준 · 사선 이탈";
            page.danger = true;
            break;
        case combat::TurretPhase::Cooldown:
            break;
        case combat::TurretPhase::Disarmed:
            page.warning = L"드론 무장 해제 · 본체 조준";
            break;
        default:
            break;
        }
    }
    if (activeBattle == &encounter && !encounter.Turrets().empty() && result == combat::EncounterResult::Running)
    {
        bool droneWarning = encounter.EnemyAlive() && encounter.Phase() == combat::TurretPhase::Warning;
        for (const auto& droneState : encounter.ExtraDrones())
        {
            droneWarning = droneWarning || droneState.Phase() == combat::DronePhase::Warning;
        }
        page.warning.clear();
        if (droneWarning)
        {
            page.warning = L"드론 조준 · 사선 이탈";
            page.danger = true;
        }
        for (const auto& turret : encounter.Turrets())
        {
            if (turret.Phase() == combat::TurretPhase::Warning)
            {
                page.warning = L"포탑 조준 · 엄폐 또는 사선 이탈";
                page.danger = true;
                break;
            }
        }
    }
    const auto& midboss = encounter.MidbossState();
    if (stage == CampaignStage::Interlock && midboss.Alive() && result == combat::EncounterResult::Running)
    {
        page.counters += L"\nE형 코어 " +
                       std::to_wstring(combat::MidbossTuning.coreHitsToKill - midboss.CoreHits()) + L" / " +
                       std::to_wstring(combat::MidbossTuning.coreHitsToKill);
        if (midboss.Phase() == combat::LaserPhase::Charging)
        {
            page.warning = L"E형 충전 · 엄폐";
            page.danger = true;
        }
        else if (midboss.Phase() == combat::LaserPhase::Firing)
        {
            page.warning = L"E형 레이저 · 사선 이탈";
            page.danger = true;
        }
        else if (midboss.CoreExposed() && page.warning.empty())
        {
            page.warning = L"E형 냉각 · 코어 사격 가능";
            page.danger = false;
        }
    }
    if (IsBossMode() && HasExternalPlayerView() && result == combat::EncounterResult::Running)
    {
        page.warning =
            boss.Phase() == combat::BossPhase::Exposed ? L"코어 노출 · 사격 가능"
            : boss.Phase() == combat::BossPhase::Warning || boss.Phase() == combat::BossPhase::Attack
                ? L"보스 사격 · 엄폐"
                : L"장갑 닫힘";
    }
    if (DeathPlaying())
    {
        page.warning = L"치명상 · 전투 불능";
        page.prompt.clear();
        page.body = L"재시작 메뉴 대기";
        page.danger = true;
        return;
    }
    switch (FindInteraction(PlayerForward()))
    {
    case Interaction::DoorLocked:
        page.prompt = L"구역 확보 후 개방 가능";
        break;
    case Interaction::OpenDoor:
        page.prompt = L"E · 문 열기";
        break;
    case Interaction::TerminalLocked:
        page.prompt = L"적과 적탄 정리 후 분석 가능";
        break;
    case Interaction::Analyze:
        page.prompt = L"E · 드론 분석";
        break;
    case Interaction::PickUpWeapon:
        page.prompt = L"E · 무기 회수";
        break;
    case Interaction::None:
        break;
    }
}

} // namespace aegis
