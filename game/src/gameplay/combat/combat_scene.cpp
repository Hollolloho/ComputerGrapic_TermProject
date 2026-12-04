// 전투 장면의 초기화, 갱신과 종료를 연결한다.
#include "combat_scene.h"
#include "gameplay/campaign/campaign_stage_fsm.h"
#include <cmath>

namespace aegis
{
bool CombatScene::Init(const std::filesystem::path& projectDirectory)
{
    if (!combatView.Init(projectDirectory))
        return false;
    Reset();
    return true;
}

void CombatScene::Reset()
{
    analysis.Reset();
    ClearPlayerView();
    feedback.Reset();
    destruction.Reset(IsCoreMode() ? core.Drones().size() + core.Turrets().size()
                                  : 1 + encounter.ExtraDrones().size() + encounter.Turrets().size());
    time.Reset();
    forceNormal = false;
    movementTimeAvailable = false;
    movementScale = 0.05;
    encounter.Reset();
    combatView.Reset();
    boss.Reset();
    core.Reset();
    bossCovered = false;
    rotY = rotX = 0;
    if (IsBossMode() || IsCoreMode())
    {
        const auto target = IsCoreMode() ? core.CoreCenter() : boss.CoreCenter();
        const auto d = glm::normalize(target - (CameraRoot() + glm::vec3(0, player::EyeHeight, 0)));
        rotX = glm::degrees(std::asin(d.y));
    }
    camera.SetPose(CameraRoot(), rotY, rotX);
    // Held input remains latched until release (R must not create a fresh shot).
    lookHeld = false;
    RememberSoundStates();
}

void CombatScene::Update(double realDeltaTime, double gameDeltaTime, float strafeAmount)
{
    if (analysis.Active())
    {
        return;
    }
    if (DeathStarted())
    {
        destruction.UpdateDeath(static_cast<float>(realDeltaTime));
        return;
    }
    ObserveDestruction();
    const auto frame = time.Advance(realDeltaTime, gameDeltaTime, forceNormal);
    realDeltaTime = frame.realDeltaTime;
    gameDeltaTime = frame.gameDeltaTime;
    if (realDeltaTime <= 0)
    {
        return;
    }
    // 충돌·피해를 먼저 처리하고, 확정된 결과로 애니메이션과 파편을 갱신한다.
    const auto previousResult = BattleResult();
    UpdateBattle(realDeltaTime, gameDeltaTime);
    if (previousResult != combat::EncounterResult::Cleared && BattleResult() == combat::EncounterResult::Cleared)
    {
        activeBattle->RecoverAfterClear();
        // 다음 구역의 적 배치를 지금 한 번 만들어 둔다. 문이 열리기 시작하면 꺼진 채로 그린다.
        const auto& state = FindStageState(stage);
        if (stage != CampaignStage::Entry && state.hasNext && ActiveExit())
            preview.Build(state.next);
    }
    if (auto* door = ActiveExit())
    {
        if (BattleResult() == combat::EncounterResult::Cleared)
            door->Unlock();
        if (door->Update(static_cast<float>(realDeltaTime)))
        {
            encounter.SyncDoorCollider(door->Collider());
        }
    }
    UpdateVisualEffects(realDeltaTime, gameDeltaTime, strafeAmount);
}

int CombatScene::PlayerHealth() const
{
    return activeBattle->Health();
}

void CombatScene::UpdateBattle(double realDeltaTime, double gameDeltaTime)
{
    const float realTime = static_cast<float>(realDeltaTime);
    const float gameTime = static_cast<float>(gameDeltaTime);
    activeBattle->Update(realTime, gameTime, PlayerEye(), PlayerForward());
}

void CombatScene::UpdateVisualEffects(double realDeltaTime, double gameDeltaTime, float strafeAmount)
{
    destruction.UpdateWorld(static_cast<float>(gameDeltaTime));
    ObserveDestruction();
    const int deathsBefore = destruction.DeathEvents();
    destruction.ObserveHealth(PlayerHealth());
    if (destruction.DeathEvents() > deathsBefore)
        PushSound(audio::SoundId::PlayerDeath);
    const bool rotateRotor = BattleResult() == combat::EncounterResult::Running &&
        (IsCoreMode() || (IsDroneMode() && encounter.EnemyAlive()) || !encounter.ExtraDrones().empty());
    combatView.Update(realDeltaTime, gameDeltaTime, strafeAmount, rotateRotor);
    // 이번 프레임에 드론이 쏜 탄마다 총구 에너지 고리를 하나씩 만든다. 가져간 기록은 비워진다.
    for (const auto& shot : activeBattle->TakeDroneShots())
    {
        combatView.OnDroneShot(shot.origin, shot.direction);
        PushSound(audio::SoundId::DroneShot, shot.origin);
    }
    // 보스가 공격한 순간마다(코어 자기장 파동 등) 청자색 전자기장 연출을 하나씩 만든다.
    for (const auto& shot : activeBattle->TakeBossShots())
    {
        combatView.OnBossFire(shot.origin, shot.direction);
        PushSound(audio::SoundId::CorePulse);
        PushSound(audio::SoundId::CorePulseBoom);
    }
    // 모든 레이저(포탑·드론 조준선, 중간 보스 빔)가 플레이어를 겨누는지로 화면 가장자리 붉은 경고를 갱신한다.
    combatView.UpdateTargetWarning(gameDeltaTime, CollectLaserTargets(static_cast<float>(gameDeltaTime)));
    feedback.Update(static_cast<float>(gameDeltaTime));
    const auto forward = PlayerForward();
    const auto right = glm::normalize(glm::cross(forward, CurrentPlayerView().up));
    const auto origin = PlayerEye() + forward * 0.8f + right * 0.22f + glm::vec3(0, -0.14f, 0);
    const int hitsBefore = feedback.DamageEvents();
    const int breaksBefore = feedback.BreakBursts();
    feedback.Observe(PlayerHealth(), Inventory().Breaks(), origin, right, forward);
    if (feedback.DamageEvents() > hitsBefore)
        PushSound(audio::SoundId::PlayerHit);
    if (feedback.BreakBursts() > breaksBefore)
        PushSound(audio::SoundId::WeaponBreak);
    CollectSounds();
}

std::vector<LaserTarget> CombatScene::CollectLaserTargets(float gameDeltaTime) const
{
    // 화면에 그리는 조건(CombatView::DrawEnemies, DrawDroneAimLines, 중간 보스 빔)과 같은 대상만 모은다.
    std::vector<LaserTarget> lasers;
    const auto eye = PlayerEye();
    if (IsCoreMode())
    {
        for (const auto& turret : core.Turrets())
            lasers.push_back(TurretLaserTarget(turret, eye, gameDeltaTime));
        for (const auto& drone : core.Drones())
            lasers.push_back(DroneLaserTarget(drone, eye));
        return lasers;
    }
    for (const auto& turret : encounter.Turrets())
        lasers.push_back(TurretLaserTarget(turret, eye, gameDeltaTime));
    if (IsBossMode())
        return lasers;
    if (encounter.IsDroneMode() && encounter.EnemyAlive())
        lasers.push_back(DroneLaserTarget(encounter.DroneState(), eye));
    for (const auto& drone : encounter.ExtraDrones())
        lasers.push_back(DroneLaserTarget(drone, eye));
    if (encounter.MidbossState().Alive())
        lasers.push_back(MidbossLaserTarget(encounter.MidbossState(), eye));
    return lasers;
}

void CombatScene::ObserveDestruction()
{
    if (IsCoreMode())
    {
        std::size_t slot = 0;
        for (const auto& state : core.Drones())
            destruction.ObserveDrone(slot++, state.Phase() != combat::DronePhase::Destroyed,
                                     state.WorldTransform(), state.DestructionDirection());
        for (const auto& turret : core.Turrets())
            destruction.ObserveEnemy(slot++, turret.Alive(), turret.BarrelTransform());
        return;
    }
    const auto& state = encounter.DroneState();
    destruction.ObserveDrone(0, IsDroneMode() && encounter.EnemyAlive(), state.WorldTransform(), state.DestructionDirection());
    if (IsBossMode()) return;

    // 기본 드론, 추가 드론, 포탑 순서로 파괴 효과 자리를 공유한다.
    std::size_t slot = 1;
    for (const auto& extra : encounter.ExtraDrones())
    {
        destruction.ObserveDrone(slot++, extra.Phase() != combat::DronePhase::Destroyed, extra.WorldTransform(), extra.DestructionDirection());
    }
    for (const auto& turret : encounter.Turrets())
    {
        destruction.ObserveEnemy(slot++, turret.Alive(), turret.BarrelTransform());
    }
}

void CombatScene::Draw(int width, int height, const CampaignEnvironment* environment,
                       const Camera* playerCamera, bool showPlayer, float weaponRaise) const
{
    if (width <= 0 || height <= 0)
        return;

    const auto player = CurrentPlayerView();
    ShotPath path{};
    const ShotPath* debugPath = nullptr;
    if (!analysis.Active() && shotDebug && Inventory().Armed() && BattleResult() == combat::EncounterResult::Running)
    {
        path = BuildShotDebug(player.forward);
        debugPath = &path;
    }

    // 출구 문이 열리기 시작한 뒤에만 문 너머의 다음 구역 적을 그린다(닫힌 문 뒤는 보이지 않는다).
    const auto* exit = ActiveExit();
    const bool showPreview = preview.Active() && exit &&
        (exit->State() == DoorState::Opening || exit->State() == DoorState::Open);
    const CombatViewState state{
        player, stage, IsCorridorMode(), TerminalPosition(), campaignDoors,
        *activeBattle, encounter, IsCoreMode() ? &core : nullptr, IsBossMode() ? &boss : nullptr,
        analysis, feedback, destruction, debugPath, showPreview ? &preview : nullptr
    };
    combatView.Draw(width, height, state, environment, playerCamera, showPlayer, weaponRaise);
}

void CombatScene::Clear()
{
    analysis.Reset();
    ClearPlayerView();
    feedback.Reset();
    combatView.Clear();
}

} // namespace aegis
