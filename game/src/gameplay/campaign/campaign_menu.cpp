#include "campaign_menu.h"
#include "loader/Texture.h"
#include <GLFW/glfw3.h>
#include <algorithm>

namespace aegis
{
namespace
{
const float MenuWidth = 1024.f;
const float MenuHeight = 768.f;
const float TitleAspect = 1672.f / 941.f;

glm::vec2 TitleScale(int width, int height)
{
    if (width <= 0 || height <= 0) return glm::vec2(1.f);
    const float aspect = static_cast<float>(width) / height;
    return {std::min(1.f, TitleAspect / aspect), std::min(1.f, aspect / TitleAspect)};
}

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
    if (!ui.Init(projectDirectory / "shaders")) return false;
    titleTexture = LoadPngTexture(projectDirectory / "asset/ui/title/aegis_main_menu.png", false, GL_CLAMP_TO_EDGE);
    return titleTexture != 0;
}

void CampaignMenu::Draw(const UiPage& page, int width, int height) const
{
    const int focus = focusedPage == page.title ? focusedButton : FirstEnabledButton(page);
    if (page.titleArt)
    {
        glm::vec2 marker(-1.f);
        if (focus > 0 && focus < static_cast<int>(page.buttons.size()))
        {
            const auto& button = page.buttons[focus];
            marker = {(button.x + 7.5f) / MenuWidth, (button.y + button.height * .5f) / MenuHeight};
        }
        ui.DrawTitle(titleTexture, TitleScale(width, height), marker);
        return;
    }
    auto drawPage = page;
    drawPage.focus = focus;
    ui.Draw(drawPage, width, height, mouseX, mouseY);
}

void CampaignMenu::Clear()
{
    if (titleTexture) glDeleteTextures(1, &titleTexture);
    titleTexture = 0;
    ui.Clear();
    mouseHeld = enterHeld = upHeld = downHeld = tabHeld = false;
    focusedButton = -1;
    focusedPage.clear();
}

UiAction CampaignMenu::SampleInput(GLFWwindow* window, bool active, const UiPage& page, bool& consumed)
{
    double x{}, y{};
    int width{}, height{};
    const glm::vec2 previousMouse(mouseX, mouseY);
    glfwGetCursorPos(window, &x, &y);
    glfwGetWindowSize(window, &width, &height);
    mouseX = width > 0 ? static_cast<float>(x) * MenuWidth / width : 0;
    mouseY = height > 0 ? static_cast<float>(y) * MenuHeight / height : 0;
    if (page.titleArt)
    {
        int framebufferWidth{}, framebufferHeight{};
        glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
        const auto scale = TitleScale(framebufferWidth, framebufferHeight);
        // 이미지 양옆이나 위아래의 여백을 빼고 버튼 좌표로 바꾼다.
        mouseX = (mouseX - MenuWidth * .5f) / scale.x + MenuWidth * .5f;
        mouseY = (mouseY - MenuHeight * .5f) / scale.y + MenuHeight * .5f;
    }
    if (glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED)
    {
        mouseX = mouseY = -1;
    }
    const bool left = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    const bool enter = glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS;
    const bool up = glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS;
    const bool down = glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS;
    const bool tab = glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS;
    const bool shift = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
                       glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;
    if (focusedPage != page.title || focusedButton < 0 ||
        focusedButton >= static_cast<int>(page.buttons.size()) || !page.buttons[focusedButton].enabled)
    {
        focusedPage = page.title;
        focusedButton = FirstEnabledButton(page);
    }
    consumed = false;
    UiAction selected = UiAction::None;
    if (active)
    {
        if (page.titleArt && previousMouse != glm::vec2(mouseX, mouseY))
        {
            for (int i = 0; i < static_cast<int>(page.buttons.size()); ++i)
                if (page.buttons[i].enabled && page.buttons[i].Contains(mouseX, mouseY))
                    focusedButton = i;
        }
        const bool previous = (up && !upHeld) || (tab && !tabHeld && shift);
        const bool next = (down && !downHeld) || (tab && !tabHeld && !shift);
        if ((previous || next) && focusedButton >= 0)
        {
            focusedButton = NextEnabledButton(page, focusedButton, previous ? -1 : 1);
            consumed = true;
        }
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
    mouseHeld = left;
    enterHeld = enter;
    upHeld = up;
    downHeld = down;
    tabHeld = tab;
    return selected;
}

UiPage CampaignMenu::Page(const CampaignFlow& flow) const
{
    UiPage page;
    if (showCredits)
    {
        page.title = L"제작 · 출처";
        page.body = L"제작: 홍준호 · 윤형균\n시간 전투 참고: SUPERHOT\n라이브러리: GLEW · GLFW · GLM · "
                    L"Assimp\n한글: Windows 맑은 고딕 (폰트 파일 미배포)\n모델·텍스처 제작: Codex · Tripo AI "
                    L"활용\n라이선스 원문: external 폴더의 각 라이브러리";
        page.buttons.push_back({UiAction::Title, L"시작 화면으로", 218, 558, 588, 52, true});
        page.footer = L"Esc 돌아가기 · Enter 선택";
        return page;
    }
    switch (flow.Screen())
    {
    case CampaignScreen::Title:
        page.title = L"AEGIS";
        page.titleArt = true;
        // 게임 시작, 조작 안내, 게임 종료, 제작·출처 순으로 이미지 글자 위치를 사용한다.
        page.buttons = {
            {UiAction::Start,   L"게임 시작", 750, 247, 170, 70},
            {UiAction::Help,    L"조작 안내", 750, 319, 170, 70},
            {UiAction::Quit,    L"게임 종료", 750, 391, 170, 70},
            {UiAction::Credits, L"제작·출처",  21, 690, 110, 54},
        };
        break;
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
        AddMenuButton(page, UiAction::Resume, L"계속하기", 414, 44);
        AddMenuButton(page, UiAction::Retry, L"처음부터 다시 시작", 466, 44);
        AddMenuButton(page, UiAction::Title, L"시작 화면으로", 518, 44);
        AddMenuButton(page, UiAction::Quit, L"게임 종료", 570, 44);
        page.footer = L"Esc / Space 계속하기 · ↑↓ 선택 · Enter 선택";
        break;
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
            page.title = L"안전 진입실";
            page.body = L"드론을 분석하거나 첫 복도로 진입하세요.";
            page.buttons.push_back({UiAction::Advance, L"복도로 진입", 744, 616, 232, 44, true});
            page.buttons.push_back({UiAction::Analyze, L"드론 분석", 744, 668, 232, 44, true});
            page.footer = L"↑↓ / Tab 선택 · Enter 확인";
        }
        break;
    }
    return page;
}

} // namespace aegis
