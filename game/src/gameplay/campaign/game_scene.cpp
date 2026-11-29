// 캠페인 진행 상태와 게임 장면의 생명주기를 연결한다.
#include "game_scene.h"

namespace aegis
{
bool GameScene::Init(const std::filesystem::path& projectDirectory)
{
    Clear();
    if (!environment.Init(projectDirectory) || !combatScene.Init(projectDirectory) ||
        !menu.Init(projectDirectory / "shaders"))
    {
        return false;
    }
    flow.ToTitle();
    LoadStage();
    return true;
}

void GameScene::Update(double realDeltaTime, double baseGameDeltaTime, float strafeAmount)
{
    if (!flow.WorldRuns())
    {
        return;
    }
    combatScene.Update(realDeltaTime, baseGameDeltaTime, strafeAmount);
    const combat::EncounterResult result = combatScene.BattleResult();
    flow.ObserveBattle(result == combat::EncounterResult::Failed && !combatScene.DeathPlaying(),
                       result == combat::EncounterResult::Cleared);
    if (result == combat::EncounterResult::Cleared && combatScene.PassedCampaignExit() && flow.Advance())
    {
        const auto view = combatScene.CurrentPlayerView();
        const auto inventory = combatScene.Inventory();
        const int health = combatScene.PlayerHealth();
        LoadStage(true);
        combatScene.CarryPlayer(health, inventory, view);
        combatScene.PlaceStagePistols();
    }
}

void GameScene::Reset()
{
    const bool reset = flow.Screen() == CampaignScreen::Victory ? flow.Restart() : flow.Retry();
    if (reset)
    {
        LoadStage();
    }
}

void GameScene::Clear()
{
    combatScene.Clear();
    environment.Clear();
    menu.Clear();
}

void GameScene::LoadStage(bool continuing)
{
    if (!continuing)
        ++playerSpawnRevision;
    switch (flow.Stage())
    {
    case CampaignStage::Entry:
        combatScene.SetCorridorMode(true);
        break;
    case CampaignStage::Corridor:
        combatScene.SetCombatMapMode(true);
        break;
    case CampaignStage::Interlock:
        combatScene.SetInterlockMode();
        break;
    case CampaignStage::Maintenance:
        combatScene.SetMaintenanceMode();
        break;

    case CampaignStage::Boss:
        combatScene.SetCoreMode();
        break;
    }
    if (!continuing)
        combatScene.PlaceStagePistols();
    environment.SetEntryCamera();
}

} // namespace aegis
