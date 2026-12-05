#include "campaign_menu.h"
#include "loader/Shader.h"
#include "loader/Texture.h"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <glm/gtc/type_ptr.hpp>

namespace aegis
{
namespace
{
const float MenuWidth = 1024.f;
const float MenuHeight = 768.f;
const float TitlePressSeconds = .12f;
const float TitleIntroSeconds = .95f;

void AddMenuButton(UiPage& page, UiAction action, const wchar_t* label, float y, float height = 52)
{
    page.buttons.push_back({action, label, 218, y, 588, height, true});
}

int FirstEnabledButton(const UiPage& page)
{
    for (int i = 0; i < static_cast<int>(page.buttons.size()); ++i)
        if (page.buttons[i].enabled)
            return i;
    return -1;
}

int NextEnabledButton(const UiPage& page, int current, int direction)
{
    const int count = static_cast<int>(page.buttons.size());
    for (int i = 0; i < count; ++i)
    {
        current = (current + direction + count) % count;
        if (page.buttons[current].enabled)
            return current;
    }
    return -1;
}
} // namespace

bool CampaignMenu::Init(const std::filesystem::path& projectDirectory)
{
    const auto shaders = projectDirectory / "shaders";
    if (!ui.Init(shaders)) return false;
    titleProgram = LoadShaderProgram(shaders / "ui.vert", shaders / "title_menu.frag");
    titleWordmark = LoadPngTexture(projectDirectory / "asset/ui/title/aegis_wordmark.png", false, GL_CLAMP_TO_EDGE);
    if (!titleProgram || !titleWordmark) return false;
    glUseProgram(titleProgram);
    glUniform1i(glGetUniformLocation(titleProgram, "wordmarkMask"), 0);
    glUseProgram(0);
    // 타이틀 화면은 매 프레임 그리므로 uniform 위치를 처음 한 번만 찾는다.
    titleClipTransformLocation = glGetUniformLocation(titleProgram, "clipTransform");
    titleIntroTimeLocation = glGetUniformLocation(titleProgram, "introTime");
    titleAspectLocation = glGetUniformLocation(titleProgram, "displayAspect");
    glGenVertexArrays(1, &titleVao);
    return titleVao != 0;
}

void CampaignMenu::Draw(const UiPage& page, int width, int height) const
{
    auto drawPage = page;
    drawPage.focus = focusedPage == page.title ? focusedButton : FirstEnabledButton(page);
    if (page.settingsMenu) drawPage.pressed = draggingSlider >= 0 ? draggingSlider : pressedButton;
    if (page.titleArt)
    {
        drawPage.pressed = pressedTitleButton;
        DrawTitle(drawPage, width, height);
    }
    else
        ui.Draw(drawPage, width, height, mouseX, mouseY);
}

void CampaignMenu::DrawTitle(const UiPage& page, int width, int height) const
{
    const float menuOpacity = glm::smoothstep(.56f, TitleIntroSeconds, titleIntroTime);
    const glm::mat4 transform(1.f);

    glDisable(GL_SCISSOR_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glUseProgram(titleProgram);
    glUniformMatrix4fv(titleClipTransformLocation, 1, GL_FALSE, glm::value_ptr(transform));
    glUniform1f(titleIntroTimeLocation, titleIntroTime);
    glUniform1f(titleAspectLocation, static_cast<float>(width) / height);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, titleWordmark);
    glBindVertexArray(titleVao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    if (menuOpacity > 0.f)
        ui.Draw(page, width, height, mouseX, mouseY, transform, menuOpacity);
}

void CampaignMenu::Clear()
{
    if (titleWordmark) glDeleteTextures(1, &titleWordmark);
    if (titleProgram) glDeleteProgram(titleProgram);
    if (titleVao) glDeleteVertexArrays(1, &titleVao);
    titleWordmark = titleProgram = titleVao = 0;
    titleIntroTime = titlePressRemaining = 0.f;
    pressedTitleButton = -1;
    pendingTitleAction = UiAction::None;
    ui.Clear();
    mouseHeld = enterHeld = upHeld = downHeld = tabHeld = false;
    leftHeld = rightHeld = false;
    draggingSlider = pressedButton = -1;
    focusedButton = -1;
    focusedPage.clear();
}

UiAction CampaignMenu::UpdateTitle(double realDeltaTime)
{
    if (!std::isfinite(realDeltaTime) || realDeltaTime <= 0.0) return UiAction::None;
    const auto dt = static_cast<float>(realDeltaTime);
    titleIntroTime = std::min(TitleIntroSeconds, titleIntroTime + dt);
    if (pendingTitleAction == UiAction::None) return UiAction::None;
    titlePressRemaining = std::max(0.f, titlePressRemaining - dt);
    if (titlePressRemaining > 0.f) return UiAction::None;
    const UiAction action = pendingTitleAction;
    pendingTitleAction = UiAction::None;
    pressedTitleButton = -1;
    return action;
}

void CampaignMenu::FocusSettings()
{
    focusedPage = L"설정";
    focusedButton = 0;
    draggingSlider = pressedButton = -1;
}

void CampaignMenu::RestoreFocus(const UiPage& page, UiAction action)
{
    focusedPage = page.title;
    focusedButton = FirstEnabledButton(page);
    for (int i = 0; i < static_cast<int>(page.buttons.size()); ++i)
        if (page.buttons[i].action == action) focusedButton = i;
    draggingSlider = pressedButton = -1;
}

UiAction CampaignMenu::SampleInput(GLFWwindow* window, bool active, const UiPage& page,
                                  GameSettings& settings, bool& consumed)
{
    double x{}, y{};
    int width{}, height{};
    glfwGetCursorPos(window, &x, &y);
    glfwGetWindowSize(window, &width, &height);
    mouseX = width > 0 ? static_cast<float>(x) * MenuWidth / width : 0;
    mouseY = height > 0 ? static_cast<float>(y) * MenuHeight / height : 0;
    if (glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED)
    {
        mouseX = mouseY = -1;
    }
    const bool left = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    const bool enter = glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS;
    const bool up = glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS ||
                    ((page.titleArt || page.entryMenu) && glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS);
    const bool down = glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS ||
                      ((page.titleArt || page.entryMenu) && glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS);
    const bool tab = glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS;
    const bool leftKey = glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS;
    const bool rightKey = glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS;
    const bool shift = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
                       glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
    if (focusedPage != page.title || focusedButton < 0 ||
        focusedButton >= static_cast<int>(page.buttons.size()) || !page.buttons[focusedButton].enabled)
    {
        focusedPage = page.title;
        focusedButton = FirstEnabledButton(page);
        draggingSlider = pressedButton = -1;
    }
    if (!active || !page.settingsMenu) draggingSlider = pressedButton = -1;
    consumed = false;
    UiAction selected = UiAction::None;
    if (active && pendingTitleAction == UiAction::None)
    {
        const bool previous = (up && !upHeld) || (tab && !tabHeld && shift);
        const bool next = (down && !downHeld) || (tab && !tabHeld && !shift);
        if ((previous || next) && focusedButton >= 0)
        {
            if (page.titleArt) titleIntroTime = TitleIntroSeconds;
            focusedButton = NextEnabledButton(page, focusedButton, previous ? -1 : 1);
            draggingSlider = pressedButton = -1;
            consumed = true;
            sounds.push_back(audio::SoundId::UiMove);
        }
        if (page.settingsMenu)
        {
            bool changed = false;
            if (focusedButton >= 0 && page.buttons[focusedButton].IsSetting())
            {
                const auto setting = page.buttons[focusedButton].setting;
                const int direction = (rightKey && !rightHeld ? 1 : 0) - (leftKey && !leftHeld ? 1 : 0);
                if (direction != 0)
                {
                    changed = settings.Set(setting, settings.Value(setting) +
                                           direction * GameSettingsConfig::Range(setting).keyStep);
                }
            }
            int hovered = -1;
            for (int i = 0; i < static_cast<int>(page.buttons.size()); ++i)
                if (page.buttons[i].enabled && page.buttons[i].Contains(mouseX, mouseY)) hovered = i;
            if (left && !mouseHeld && hovered >= 0)
            {
                focusedButton = hovered;
                const auto& control = page.buttons[hovered];
                if (control.IsSlider())
                {
                    if (mouseX >= control.TrackLeft() && mouseX <= control.TrackLeft() + control.TrackWidth())
                        draggingSlider = hovered;
                }
                else pressedButton = hovered;
            }
            if (left && draggingSlider >= 0)
            {
                const auto& slider = page.buttons[draggingSlider];
                const auto range = GameSettingsConfig::Range(slider.setting);
                const float amount = std::clamp((mouseX - slider.TrackLeft()) / slider.TrackWidth(), 0.f, 1.f);
                changed = settings.Set(slider.setting, range.minimum + amount * (range.maximum - range.minimum)) || changed;
            }
            const bool wasDragging = draggingSlider >= 0;
            if (!left)
            {
                // 끌기 중에는 파일을 쓰지 않고 손을 뗄 때 한 번 저장한다.
                if (wasDragging) settings.Save();
                draggingSlider = -1;
                if (mouseHeld && pressedButton >= 0 && hovered == pressedButton)
                {
                    const auto& control = page.buttons[pressedButton];
                    if (control.setting == GameSetting::Resolution)
                    {
                        const int direction = control.ArrowDirection(mouseX);
                        changed = settings.Set(control.setting, settings.Value(control.setting) + direction) || changed;
                    }
                    else selected = control.action;
                }
                pressedButton = -1;
            }
            if (enter && !enterHeld && focusedButton >= 0 && !page.buttons[focusedButton].IsSetting())
                selected = page.buttons[focusedButton].action;
            if (changed) sounds.push_back(audio::SoundId::UiSliderTick);
            if (changed && draggingSlider < 0) settings.Save();
            // 설정이 입력을 소유한다. 클릭이나 Enter가 전투로 새지 않게 한다.
            consumed = true;
        }
        else
        {
            bool pointerConsumed = false;
            const auto action = KoreanUi::Hit(page, mouseX, mouseY, pointerConsumed);
            const bool overUi = pointerConsumed;
            consumed = consumed || (left && overUi);
            if (left && !mouseHeld && overUi)
            {
                selected = action;
                for (int i = 0; i < static_cast<int>(page.buttons.size()); ++i)
                    if (page.buttons[i].enabled && page.buttons[i].Contains(mouseX, mouseY))
                        focusedButton = i;
            }
            else if (enter && !enterHeld && focusedButton >= 0)
            {
                consumed = true;
                selected = page.buttons[focusedButton].action;
            }
        }
    }
    if (selected != UiAction::None)
    {
        const bool back = selected == UiAction::SettingsBack || selected == UiAction::Title || selected == UiAction::Resume;
        sounds.push_back(back ? audio::SoundId::UiBack : audio::SoundId::UiSelect);
    }
    if (page.titleArt && selected != UiAction::None)
    {
        // 한 번의 입력을 예약하고 확인 효과가 끝난 뒤 실제 동작을 실행한다.
        titleIntroTime = TitleIntroSeconds;
        pendingTitleAction = selected;
        pressedTitleButton = focusedButton;
        titlePressRemaining = TitlePressSeconds;
        selected = UiAction::None;
    }
    consumed = consumed || pendingTitleAction != UiAction::None;
    mouseHeld = left;
    enterHeld = enter;
    upHeld = up;
    downHeld = down;
    tabHeld = tab;
    leftHeld = leftKey;
    rightHeld = rightKey;
    return selected;
}

UiPage CampaignMenu::Page(const CampaignFlow& flow, const GameSettings& settings) const
{
    UiPage page;
    if (showCredits)
    {
        page.title = L"제작 · 출처";
        page.body = L"제작: 홍준호 · 윤형균\n시간 전투 참고: SUPERHOT\n라이브러리: GLEW · GLFW · GLM · "
                    L"Assimp · miniaudio\n효과음: ElevenLabs · Kenney · OpenGameArt\n배경음: ElevenLabs Music\n"
                    L"한글: Windows 맑은 고딕 (폰트 파일 미배포)\n"
                    L"모델·텍스처 제작: Codex · Tripo AI "
                    L"활용\n라이선스 원문: external 폴더의 각 라이브러리";
        page.buttons.push_back({UiAction::Title, L"시작 화면으로", 218, 558, 588, 52, true});
        page.footer = L"Esc 돌아가기 · Enter 선택";
        return page;
    }
    switch (flow.Screen())
    {
    case CampaignScreen::Title:
    {
        page.title = L"AEGIS";
        page.titleArt = true;
        const float left = 70;
        const float width = 244;
        page.buttons = {
            {UiAction::Start,   L"게임 시작", left, 327, width, 56},
            {UiAction::Help,    L"조작 안내", left, 389, width, 51},
            {UiAction::Settings,L"설정", left, 446, width, 51},
            {UiAction::Quit,    L"게임 종료", left, 503, width, 51},
            {UiAction::Credits, L"제작·출처", left, 576, width, 44},
        };
        page.footer = L"↑↓ / Tab 이동  ·  Enter 선택";
        break;
    }
    case CampaignScreen::Help:
        page.title = L"조작 안내";
        page.body = L"WASD 이동 · 마우스 시점 · 좌클릭 사격\n"
                    L"정지 5% · 실제 이동량에 따라 시간 진행\n"
                    L"사격 후 0.25초 정상 진행 · Shift 정상 진행\n"
                    L"권총 4발 · 마지막 발을 쏘면 파손 · 빈손에서 E 무기 회수\n"
                    L"G 내려놓기 · R 처음부터 다시 시작 · Esc 일시정지\n"
                    L"구역 확보 후 문 앞에서 E · 열린 문 통과\n"
                    L"E 분석 · 드래그 공전 · 휠 확대 · E/Esc 닫기";
        AddMenuButton(page, UiAction::Title, L"시작 화면으로", 558);
        page.footer = L"↑↓ / Tab 선택 이동 · Enter 선택 · Esc 돌아가기";
        break;
    case CampaignScreen::Paused:
        page.title = L"일시정지";
        page.body = L"다시 시작하면 안전 진입실로 돌아갑니다.";
        AddMenuButton(page, UiAction::Resume, L"계속하기", 362, 44);
        AddMenuButton(page, UiAction::Settings, L"설정", 414, 44);
        AddMenuButton(page, UiAction::Retry, L"처음부터 다시 시작", 466, 44);
        AddMenuButton(page, UiAction::Title, L"시작 화면으로", 518, 44);
        AddMenuButton(page, UiAction::Quit, L"게임 종료", 570, 44);
        page.footer = L"Esc / Space 계속하기 · ↑↓ 선택 · Enter 선택";
        break;
    case CampaignScreen::Settings:
    {
        page.title = L"설정";
        page.settingsMenu = true;
        page.body = L"볼륨은 총성과 발소리에 적용됩니다.";
        const struct { GameSetting setting; const wchar_t* label; } rows[] = {
            {GameSetting::Resolution, L"창 해상도"}, {GameSetting::MouseSensitivity, L"마우스 감도"},
            {GameSetting::MasterVolume, L"마스터 볼륨"}, {GameSetting::SfxVolume, L"효과음 볼륨"}
        };
        float rowY = SettingsLayout::RowY;
        for (const auto& row : rows)
        {
            page.buttons.push_back({UiAction::None, row.label, SettingsLayout::Left, rowY, SettingsLayout::Width,
                SettingsLayout::RowHeight, true, row.setting, settings.Value(row.setting)});
            rowY += SettingsLayout::RowGap;
        }
        const float buttonWidth = SettingsLayout::Width * .48f;
        page.buttons.push_back({UiAction::ResetDefaults, L"기본값 복원", SettingsLayout::Left,
            SettingsLayout::ButtonY, buttonWidth, SettingsLayout::ButtonHeight});
        page.buttons.push_back({UiAction::SettingsBack, L"뒤로", SettingsLayout::Left + SettingsLayout::Width - buttonWidth,
            SettingsLayout::ButtonY, buttonWidth, SettingsLayout::ButtonHeight});
        if (!settings.LastSaveSucceeded()) page.warning = L"설정을 저장하지 못했습니다. 뒤로 가면 다시 저장합니다.";
        page.footer = L"↑↓ / Tab 이동 · ←→ 조절 · Enter 선택 · Esc 뒤로";
        break;
    }
    case CampaignScreen::Failed:
        page.title = L"임무 실패";
        page.body = L"다시 시작하면 안전 진입실로 돌아갑니다.";
        AddMenuButton(page, UiAction::Retry, L"처음부터 다시 시작", 430);
        AddMenuButton(page, UiAction::Title, L"시작 화면으로", 494);
        AddMenuButton(page, UiAction::Quit, L"게임 종료", 558);
        page.footer = L"R 재시작 · ↑↓ 선택 · Enter 선택";
        break;
    case CampaignScreen::Victory:
        page.title = L"작전 성공";
        page.body = L"중앙 AI 코어를 파괴했습니다.\n다시 시작하면 안전 진입실로 돌아갑니다.";
        AddMenuButton(page, UiAction::Restart, L"처음부터 다시 시작", 430);
        AddMenuButton(page, UiAction::Title, L"시작 화면으로", 494);
        AddMenuButton(page, UiAction::Quit, L"게임 종료", 558);
        page.footer = L"R 처음부터 다시 시작 · ↑↓ 선택 · Enter 선택";
        break;
    case CampaignScreen::Playing:
        page.panel = false;
        if (flow.Stage() == CampaignStage::Entry)
        {
            page.entryMenu = true;
            page.title = L"작전 준비";
            page.body = L"07번 격리 통로를 지나 AI 코어 무력화";
            page.buttons = {
                {UiAction::Advance, L"작전 진입", MenuWidth - 48 - 218, 648, 218, 59},
                {UiAction::Analyze, L"드론 분석", MenuWidth - 48 - 218 - 14 - 184, 648, 184, 59},
            };
            page.footer = L"←→ / Tab 이동  ·  Enter 선택  ·  Esc 메뉴";
        }
        break;
    }
    return page;
}

} // namespace aegis
