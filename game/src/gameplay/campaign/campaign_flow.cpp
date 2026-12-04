#include "campaign_flow.h"
#include "campaign_stage_fsm.h"

namespace aegis
{
bool CampaignFlow::Start()
{
    if (screen != CampaignScreen::Title)
    {
        return false;
    }
    stage = CampaignStage::Entry;
    screen = CampaignScreen::Playing;
    return true;
}

bool CampaignFlow::ShowHelp()
{
    if (screen != CampaignScreen::Title)
    {
        return false;
    }
    screen = CampaignScreen::Help;
    return true;
}

bool CampaignFlow::Advance()
{
    if (screen != CampaignScreen::Playing)
    {
        return false;
    }
    // 진행 전이는 상태표의 다음 스테이지로만 간다.
    const auto& state = FindStageState(stage);
    if (!state.hasNext)
    {
        return false;
    }
    stage = state.next;
    return true;
}

bool CampaignFlow::JumpTo(CampaignStage target)
{
    screenStack.clear();
    stage = target;
    screen = CampaignScreen::Playing;
    return true;
}

bool CampaignFlow::OpenSettings()
{
    if (screen != CampaignScreen::Title && screen != CampaignScreen::Paused) return false;
    screenStack.push_back(screen);
    screen = CampaignScreen::Settings;
    return true;
}

bool CampaignFlow::CloseSettings()
{
    if (screen != CampaignScreen::Settings || screenStack.empty()) return false;
    screen = screenStack.back();
    screenStack.pop_back();
    return true;
}

bool CampaignFlow::TogglePause()
{
    if (screen == CampaignScreen::Playing)
    {
        screen = CampaignScreen::Paused;
        return true;
    }
    if (screen == CampaignScreen::Paused)
    {
        screen = CampaignScreen::Playing;
        return true;
    }
    return false;
}

bool CampaignFlow::ObserveBattle(bool failed, bool cleared)
{
    if (!WorldRuns())
    {
        return false;
    }
    if (failed)
    {
        screen = CampaignScreen::Failed;
        return true;
    }
    if (cleared && stage == CampaignStage::Boss)
    {
        screen = CampaignScreen::Victory;
        return true;
    }
    return false;
}

bool CampaignFlow::Retry()
{
    if (screen != CampaignScreen::Failed && screen != CampaignScreen::Paused &&
        screen != CampaignScreen::Playing)
    {
        return false;
    }
    stage = CampaignStage::Entry;
    screen = CampaignScreen::Playing;
    return true;
}

bool CampaignFlow::Restart()
{
    if (screen != CampaignScreen::Victory && screen != CampaignScreen::Failed)
    {
        return false;
    }
    stage = CampaignStage::Entry;
    screen = CampaignScreen::Playing;
    return true;
}

void CampaignFlow::ToTitle()
{
    screenStack.clear();
    stage = CampaignStage::Entry;
    screen = CampaignScreen::Title;
}
} // namespace aegis
