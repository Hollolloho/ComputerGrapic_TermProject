// 캠페인 진행 상태와 게임 장면의 생명주기를 연결한다.
#include "game_scene.h"

namespace aegis
{
bool GameScene::Init(const std::filesystem::path& projectDirectory)
{
    Clear();
    settings.Load();
    if (!environment.Init(projectDirectory) || !combatScene.Init(projectDirectory) ||
        !menu.Init(projectDirectory))
    {
        return false;
    }
    // 소리 장치가 없어도 게임은 소리 없이 시작한다.
    audio.Init(projectDirectory);
    flow.ToTitle();
    LoadStage();
    return true;
}

void GameScene::Update(double realDeltaTime, double baseGameDeltaTime, float strafeAmount)
{
    UpdateWorld(realDeltaTime, baseGameDeltaTime, strafeAmount);
    UpdateAudio(realDeltaTime);
}

void GameScene::UpdateWorld(double realDeltaTime, double baseGameDeltaTime, float strafeAmount)
{
    if (flow.Stage() == CampaignStage::Entry || transition.Active())
        environment.Update(static_cast<float>(realDeltaTime));
    if (transition.Active())
    {
        transition.Update(realDeltaTime, combatScene.EntryDoor());
        return;
    }
    if (flow.Screen() == CampaignScreen::Title && !menu.CreditsVisible())
    {
        ChooseAction(menu.UpdateTitle(realDeltaTime));
        return;
    }
    if (!flow.WorldRuns())
    {
        return;
    }
    if (flow.Stage() == CampaignStage::Corridor)
        combatScene.EntryDoor().Update(static_cast<float>(realDeltaTime));
    combatScene.Update(realDeltaTime, baseGameDeltaTime, strafeAmount);
    const combat::EncounterResult result = combatScene.BattleResult();
    flow.ObserveBattle(result == combat::EncounterResult::Failed && !combatScene.DeathPlaying(),
                       result == combat::EncounterResult::Cleared);
    if (result == combat::EncounterResult::Cleared && combatScene.PassedCampaignExit() && flow.Advance())
        EnterStage(true);
}

bool GameScene::JumpToStage(CampaignStage target)
{
    if (transition.Active() || !flow.JumpTo(target))
        return false;
    EnterStage(false);
    return true;
}

void GameScene::EnterStage(bool continuing)
{
    if (!continuing)
    {
        // 앞 스테이지들을 정상 진행했을 때처럼 지나온 출구만 열어 둔다.
        combatScene.PrepareDoorsFor(flow.Stage());
        LoadStage();
        return;
    }
    const auto view = combatScene.CurrentPlayerView();
    const auto inventory = combatScene.Inventory();
    const int health = combatScene.PlayerHealth();
    LoadStage(true);
    combatScene.CarryPlayer(health, inventory, view);
    combatScene.PlaceStagePistols();
    // 문 너머에서 꺼진 채 보이던 적이 같은 자리에서 가까운 순서로 켜진다.
    combatScene.StartPowerOn();
}

void GameScene::Reset()
{
    if (transition.Active()) return;
    if (SettingsActive()) ApplyAction(UiAction::SettingsBack);
    const bool reset = flow.Screen() == CampaignScreen::Victory ? flow.Restart() : flow.Retry();
    if (reset)
    {
        LoadStage();
    }
}

void GameScene::Clear()
{
    transition.Clear();
    combatScene.Clear();
    environment.Clear();
    menu.Clear();
    audio.Shutdown();
}

void GameScene::LoadStage(bool continuing)
{
    if (!continuing)
        ++playerSpawnRevision;
    // 바로가기·재시작·다음 구역 모두 앞 구역의 효과음과 반복음을 끊고 시작한다.
    audio.StopEffects();
    combatScene.LoadStage(flow.Stage());
    if (!continuing)
        combatScene.PlaceStagePistols();
}

} // namespace aegis
