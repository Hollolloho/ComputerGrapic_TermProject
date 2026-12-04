// 메뉴의 선택 결과를 캠페인 진행과 전투 장면에 전달한다.
#include "game_scene.h"
#include "campaign_stage_fsm.h"

namespace aegis
{
void GameScene::SampleInput(GLFWwindow* window, bool canReceiveInput, bool fireClicked)
{
    inputActive = canReceiveInput;
    bool consumed = false;
    const auto action = menu.SampleInput(window, canReceiveInput && !transition.Active() && !AnalysisActive(),
                                         Page(), settings, consumed);
    ChooseAction(action);
    const bool combatInputActive = canReceiveInput && !transition.Active() && !consumed &&
                                   (flow.WorldRuns() || AnalysisActive());
    combatScene.SampleInput(window, combatInputActive, fireClicked);
}

void GameScene::ChooseAction(UiAction action)
{
    ApplyAction(action);
}

void GameScene::ApplyAction(UiAction action)
{
    if (action != UiAction::Credits && action != UiAction::None)
    {
        menu.ShowCredits(false);
    }
    switch (action)
    {
    case UiAction::Start:
        if (flow.Start())
        {
            LoadStage();
            transition.BeginApproach();
        }
        break;
    case UiAction::Credits:
        menu.ShowCredits(true);
        break;
    case UiAction::Help:
        flow.ShowHelp();
        break;
    case UiAction::Settings:
        if (flow.OpenSettings()) menu.FocusSettings();
        break;
    case UiAction::SettingsBack:
        if (SettingsActive())
        {
            settings.Save();
            flow.CloseSettings();
            menu.RestoreFocus(menu.Page(flow, settings), UiAction::Settings);
        }
        break;
    case UiAction::ResetDefaults:
        if (SettingsActive())
        {
            settings.ResetDefaults();
            settings.Save();
        }
        break;
    case UiAction::Title:
        flow.ToTitle();
        LoadStage();
        break;
    case UiAction::Advance:
        if (flow.Stage() == CampaignStage::Entry && !AnalysisActive() && flow.Advance())
        {
            LoadStage();
            transition.BeginEntry(combatScene.EntryDoor());
        }
        break;
    case UiAction::Analyze:
        if (flow.Screen() == CampaignScreen::Playing && flow.Stage() == CampaignStage::Entry)
        {
            combatScene.OpenEntryAnalysis();
        }
        break;
    case UiAction::Resume:
        if (flow.Screen() == CampaignScreen::Paused)
        {
            flow.TogglePause();
        }
        break;
    case UiAction::Retry:
        if (flow.Retry())
        {
            LoadStage();
        }
        break;
    case UiAction::Restart:
        if (flow.Restart())
        {
            LoadStage();
        }
        break;
    case UiAction::Quit:
        quitRequested = true;
        break;
    case UiAction::None:
        break;
    }
}

bool GameScene::TogglePause()
{
    if (transition.Active()) return false;
    if (SettingsActive())
    {
        ApplyAction(UiAction::SettingsBack);
        audio.Play(audio::SoundId::UiBack);
        return true;
    }
    if (menu.CreditsVisible())
    {
        menu.ShowCredits(false);
        audio.Play(audio::SoundId::UiBack);
        return true;
    }
    if (flow.Screen() == CampaignScreen::Help)
    {
        ApplyAction(UiAction::Title);
        return true;
    }
    if (!flow.TogglePause())
        return false;
    audio.Play(audio::SoundId::UiPause);
    return true;
}

UiPage GameScene::Page() const
{
    auto page = menu.Page(flow, settings);
    if (!menu.CreditsVisible() && flow.Screen() == CampaignScreen::Playing &&
        flow.Stage() != CampaignStage::Entry)
    {
        combatScene.PopulateHud(page);
        page.title.clear();
        page.body.clear();
        page.counters.clear();
        page.footer.clear();
        page.timeStatus.clear();
    }
    // F5/F6으로 소리 후보를 바꾼 직후에는 지금 번호를 잠깐 보여 준다.
    if (auditionLabelTime > 0 && page.warning.empty())
    {
        page.warning = AuditionLabel();
        page.danger = false;
    }
    // 입력을 받지 않는 프레임에는 이전 전투 상태 대신 정지 안내를 보여준다.
    if (!page.panel && !inputActive)
    {
        page.warning = L"입력 중지";
        page.danger = false;
    }
    return page;
}

std::string GameScene::StatusTitle() const
{
    const char* screen = "PLAYING";
    switch (flow.Screen())
    {
    case CampaignScreen::Title:   screen = "TITLE"; break;
    case CampaignScreen::Help:    screen = "HELP"; break;
    case CampaignScreen::Playing: break;
    case CampaignScreen::Paused:  screen = "PAUSED"; break;
    case CampaignScreen::Settings: screen = "SETTINGS"; break;
    case CampaignScreen::Failed:  screen = "FAILED"; break;
    case CampaignScreen::Victory: screen = "VICTORY"; break;
    }
    if (menu.CreditsVisible())
    {
        screen = "CREDITS";
    }
    const char* stage = FindStageState(flow.Stage()).name;
    return std::string("AEGIS CAMPAIGN | ") + screen + " | " + stage + " | " +
           combatScene.StatusTitle(false) + combatScene.TimeDebug();
}

} // namespace aegis
