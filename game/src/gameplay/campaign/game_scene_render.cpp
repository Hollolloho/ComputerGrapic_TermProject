// 환경, 전투와 메뉴 화면을 현재 진행 상태에 맞춰 연결한다.
#include "game_scene.h"
#include "camera/Camera.h"

namespace aegis
{
void GameScene::Draw(int width, int height, const Camera* playerCamera) const
{
    if (width <= 0 || height <= 0)
    {
        return;
    }
    if (!transition.Active())
    {
        DrawCurrent(width, height, playerCamera);
        return;
    }
    if (transition.EnteringCorridor())
    {
        const auto view = CurrentPlayerView();
        const float remaining = 1.f - transition.WalkProgress();
        Camera entrance;
        entrance.camPos = view.eye - view.forward * (.8f * remaining);
        entrance.camPos.y += .025f * remaining;
        entrance.camTarget = entrance.camPos + view.forward;
        entrance.camUp = view.up;
        entrance.fovy = view.verticalFovDegrees;
        entrance.UpdateView();
        entrance.UpdateProjection(width, height);
        DrawCurrent(width, height, &entrance, transition.ShowUi() ? 1.f : 0.f);
    }
    else if (transition.ShowUi())
    {
        DrawCurrent(width, height, playerCamera);
        return;
    }
    else if (transition.NeedsCapture(width, height))
    {
        DrawCurrent(width, height, playerCamera, 0.f);
        transition.Capture(width, height);
    }
    transition.Draw(width, height);
}

void GameScene::DrawCurrent(int width, int height, const Camera* playerCamera, float uiOpacity) const
{
    if (AnalysisActive())
    {
        combatScene.Draw(width, height, &environment, playerCamera);
        UiPage page;
        page.panel = false;
        page.title = L"S-07 드론 분석";
        page.counters = L"시야각 " + std::to_wstring(static_cast<int>(combatScene.AnalysisState().FieldOfView())) + L"°";
        page.footer = L"드래그 회전    휠 확대·축소    E / Esc 돌아가기";
        menu.Draw(page, width, height, uiOpacity);
        return;
    }
    const auto page = Page();
    if (page.titleArt || page.entryArt)
    {
        menu.Draw(page, width, height, uiOpacity);
        return;
    }
    if (flow.Stage() == CampaignStage::Entry && flow.Screen() == CampaignScreen::Paused)
    {
        menu.DrawEntryBackground(width, height);
    }
    else if (flow.Stage() == CampaignStage::Entry || flow.Screen() == CampaignScreen::Help)
    {
        environment.DrawEntry(width, height);
    }
    else
    {
        combatScene.Draw(width, height, &environment, playerCamera);
    }
    menu.Draw(page, width, height, uiOpacity);
}

} // namespace aegis
