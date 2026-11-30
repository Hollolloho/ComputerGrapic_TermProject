// 환경, 전투와 메뉴 화면을 현재 진행 상태에 맞춰 연결한다.
#include "game_scene.h"
#include "camera/Camera.h"

namespace aegis
{
void GameScene::Draw(int width, int height, const Camera* playerCamera) const
{
    if (width <= 0 || height <= 0)
        return;

    if (AnalysisActive())
    {
        combatScene.Draw(width, height, &environment, playerCamera);
        UiPage page;
        page.panel = false;
        page.title = L"S-07 드론 분석";
        page.counters = L"시야각 " + std::to_wstring(static_cast<int>(combatScene.AnalysisState().FieldOfView())) + L"°";
        page.footer = L"드래그 회전    휠 확대·축소    E / Esc 돌아가기";
        menu.Draw(page, width, height);
        return;
    }

    if (flow.Stage() == CampaignStage::Entry || transition.Active())
    {
        const auto view = transition.View(flow.Screen() == CampaignScreen::Title, CurrentPlayerView());
        Camera entrance;
        entrance.camPos = view.eye;
        entrance.camTarget = view.eye + view.forward;
        entrance.camUp = view.up;
        entrance.fovy = view.verticalFovDegrees;
        entrance.UpdateView();
        entrance.UpdateProjection(width, height);
        if (flow.Stage() == CampaignStage::Entry)
        {
            const auto scene = entrance.projection * entrance.view;
            environment.DrawEntry(width, height, scene, view.eye, combatScene.EntryDoor());
            combatScene.DrawHangarDrone(scene);
        }
        else
        {
            combatScene.Draw(width, height, &environment, &entrance, false, transition.WeaponRaise());
        }
    }
    else
    {
        combatScene.Draw(width, height, &environment, playerCamera);
    }

    if (!transition.Active())
        menu.Draw(Page(), width, height);
}

} // namespace aegis
