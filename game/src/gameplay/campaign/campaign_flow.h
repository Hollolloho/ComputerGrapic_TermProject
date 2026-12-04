#pragma once
#include <vector>

namespace aegis
{
enum class CampaignStage
{
    Entry,
    Corridor,
    Interlock,
    Maintenance,
    Boss
};
enum class CampaignScreen
{
    Title,
    Help,
    Playing,
    Paused,
    Settings,
    Failed,
    Victory
};

class CampaignFlow
{
public:
    bool Start();
    bool ShowHelp();
    bool Advance();
    // F키 바로가기: 어느 화면에서든(입구 연출 중 제외는 GameScene이 판단) target 스테이지를 플레이 상태로 시작한다.
    bool JumpTo(CampaignStage target);
    bool TogglePause();
    bool OpenSettings();
    bool CloseSettings();
    bool ObserveBattle(bool failed, bool cleared);
    bool Retry();
    bool Restart();
    void ToTitle();

    CampaignStage Stage() const
    {
        return stage;
    }

    CampaignScreen Screen() const
    {
        return screen;
    }

    bool WorldRuns() const
    {
        return screen == CampaignScreen::Playing && stage != CampaignStage::Entry;
    }

private:
    CampaignStage stage{CampaignStage::Entry};
    CampaignScreen screen{CampaignScreen::Title};
    std::vector<CampaignScreen> screenStack;
};
} // namespace aegis
