// 환경, 전투와 메뉴 화면을 현재 진행 상태에 맞춰 연결한다.
#include "game_scene.h"

namespace aegis
{
void GameScene::Draw(int width, int height, const Camera* playerCamera) const
{
    if (width <= 0 || height <= 0)
    {
        return;
    }
    if (AnalysisActive())
    {
        combatScene.Draw(width, height, &environment, playerCamera);
        UiPage page;
        page.panel = false;
        page.title = L"S-07 분석";
        page.counters = L"FOV " + std::to_wstring(static_cast<int>(combatScene.AnalysisState().FieldOfView())) + L"°";
        page.footer = L"드래그: 공전    휠: 확대    E / Esc: 닫기";
        menu.Draw(page, width, height);
        return;
    }
    const auto page = Page();
    if (page.titleArt)
    {
        menu.Draw(page, width, height);
        return;
    }
    if (flow.Stage() == CampaignStage::Entry || flow.Screen() == CampaignScreen::Help)
    {
        environment.DrawEntry(width, height);
    }
    else
    {
        combatScene.Draw(width, height, &environment, playerCamera);
    }
    menu.Draw(page, width, height);
}

} // namespace aegis
