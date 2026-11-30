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
const float TitleAspect = 1672.f / 941.f;
const float TitlePressSeconds = .12f;
const float TitleIntroSeconds = .95f;

glm::vec2 ArtScale(int width, int height, float artAspect)
{
    if (width <= 0 || height <= 0) return glm::vec2(1.f);
    const float aspect = static_cast<float>(width) / height;
    return {std::min(1.f, artAspect / aspect), std::min(1.f, aspect / artAspect)};
}

glm::mat4 ArtTransform(const glm::vec2& scale)
{
    glm::mat4 transform(1.f);
    transform[0].x = scale.x;
    transform[1].y = scale.y;
    return transform;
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
    const auto shaders = projectDirectory / "shaders";
    if (!ui.Init(shaders)) return false;
    titleProgram = LoadShaderProgram(shaders / "ui.vert", shaders / "title_menu.frag");
    titleTexture = LoadPngTexture(projectDirectory / "asset/ui/title/aegis_main_menu.png", false, GL_CLAMP_TO_EDGE);
    titleWordmark = LoadPngTexture(projectDirectory / "asset/ui/title/aegis_wordmark.png", false, GL_CLAMP_TO_EDGE);
    if (!titleProgram || !titleTexture || !titleWordmark) return false;
    glUseProgram(titleProgram);
    glUniform1i(glGetUniformLocation(titleProgram, "titleImage"), 0);
    glUniform1i(glGetUniformLocation(titleProgram, "wordmarkMask"), 1);
    entryProgram = LoadShaderProgram(shaders / "ui.vert", shaders / "entry_menu.frag");
    entryTexture = LoadPngTexture(projectDirectory / "asset/ui/entry/aegis_drone_bay.png", false, GL_CLAMP_TO_EDGE);
    if (!entryProgram || !entryTexture) return false;
    entryTransformLocation = glGetUniformLocation(entryProgram, "clipTransform");
    glBindTexture(GL_TEXTURE_2D, entryTexture);
    GLint imageWidth{}, imageHeight{};
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &imageWidth);
    glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &imageHeight);
    glBindTexture(GL_TEXTURE_2D, 0);
    if (entryTransformLocation < 0 || imageWidth <= 0 || imageHeight <= 0) return false;
    entryAspect = static_cast<float>(imageWidth) / imageHeight;
    glUseProgram(entryProgram);
    glUniform1i(glGetUniformLocation(entryProgram, "bayImage"), 0);
    glUseProgram(0);
    glGenVertexArrays(1, &titleVao);
    return titleVao != 0;
}

void CampaignMenu::Draw(const UiPage& page, int width, int height, float opacity) const
{
    if (page.titleArt)
    {
        DrawTitle(page, width, height, opacity);
        return;
    }
    auto drawPage = page;
    drawPage.focus = focusedPage == page.title ? focusedButton : FirstEnabledButton(page);
    if (page.entryArt)
    {
        DrawEntryBackground(width, height);
        if (opacity <= 0.f) return;
        const auto scale = ArtScale(width, height, entryAspect);
        const int uiWidth = std::max(1, static_cast<int>(std::round(width * scale.x)));
        const int uiHeight = std::max(1, static_cast<int>(std::round(height * scale.y)));
        ui.Draw(drawPage, uiWidth, uiHeight, mouseX, mouseY, ArtTransform(scale), opacity);
        return;
    }
    if (opacity > 0.f)
        ui.Draw(drawPage, width, height, mouseX, mouseY, glm::mat4(1.f), opacity);
}

void CampaignMenu::DrawEntryBackground(int width, int height) const
{
    const auto transform = ArtTransform(ArtScale(width, height, entryAspect));
    glDisable(GL_SCISSOR_TEST);
    const GLfloat black[] = {0.f, 0.f, 0.f, 1.f};
    glClearBufferfv(GL_COLOR, 0, black);
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glUseProgram(entryProgram);
    glUniformMatrix4fv(entryTransformLocation, 1, GL_FALSE, glm::value_ptr(transform));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, entryTexture);
    glBindVertexArray(titleVao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

void CampaignMenu::DrawTitle(const UiPage& page, int width, int height, float opacity) const
{
    const auto scale = ArtScale(width, height, TitleAspect);
    const float menuOpacity = glm::smoothstep(.56f, TitleIntroSeconds, titleIntroTime) * opacity;
    const auto transform = ArtTransform(scale);

    // 그리기와 입력이 같은 버튼 위치를 사용한다.
    std::array<glm::vec4, 4> boxes{};
    for (std::size_t i = 0; i < boxes.size(); ++i)
    {
        const auto& button = page.buttons[i];
        boxes[i] = {button.x / MenuWidth, button.y / MenuHeight,
                    button.width / MenuWidth, button.height / MenuHeight};
    }

    glDisable(GL_SCISSOR_TEST);
    const GLfloat black[] = {0.f, 0.f, 0.f, 1.f};
    glClearBufferfv(GL_COLOR, 0, black);
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glUseProgram(titleProgram);
    glUniformMatrix4fv(glGetUniformLocation(titleProgram, "clipTransform"), 1, GL_FALSE, glm::value_ptr(transform));
    glUniform1f(glGetUniformLocation(titleProgram, "titleTime"), titleTime);
    glUniform1f(glGetUniformLocation(titleProgram, "introTime"), titleIntroTime);
    glUniform1f(glGetUniformLocation(titleProgram, "menuOpacity"), menuOpacity);
    glUniform1f(glGetUniformLocation(titleProgram, "wordmarkOpacity"), opacity);
    glUniform4fv(glGetUniformLocation(titleProgram, "buttonBoxes[0]"), static_cast<GLsizei>(boxes.size()),
                 glm::value_ptr(boxes[0]));
    glUniform1fv(glGetUniformLocation(titleProgram, "buttonGlow[0]"), static_cast<GLsizei>(titleGlow.size()), titleGlow.data());
    glUniform1i(glGetUniformLocation(titleProgram, "pressedButton"), pressedTitleButton);
    glUniform1f(glGetUniformLocation(titleProgram, "pressProgress"), 1.f - titlePressRemaining / TitlePressSeconds);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, titleTexture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, titleWordmark);
    glBindVertexArray(titleVao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);

    // 배경만 움직이고 메뉴 글자는 같은 위치에 유지한다.
    const int textWidth = std::max(1, static_cast<int>(std::round(width * scale.x)));
    const int textHeight = std::max(1, static_cast<int>(std::round(height * scale.y)));
    if (menuOpacity > 0.f)
        ui.Draw(page, textWidth, textHeight, -1.f, -1.f, transform, menuOpacity);
}

void CampaignMenu::Clear()
{
    if (titleTexture) glDeleteTextures(1, &titleTexture);
    if (titleWordmark) glDeleteTextures(1, &titleWordmark);
    if (titleProgram) glDeleteProgram(titleProgram);
    if (titleVao) glDeleteVertexArrays(1, &titleVao);
    if (entryTexture) glDeleteTextures(1, &entryTexture);
    if (entryProgram) glDeleteProgram(entryProgram);
    entryTexture = entryProgram = 0;
    entryTransformLocation = -1;
    titleTexture = titleWordmark = titleProgram = titleVao = 0;
    titleTime = titleIntroTime = titlePressRemaining = 0.f;
    titleGlow = {.58f, 0.f, 0.f, 0.f};
    hoveredTitleButton = pressedTitleButton = -1;
    pendingTitleAction = UiAction::None;
    ui.Clear();
    mouseHeld = enterHeld = upHeld = downHeld = tabHeld = false;
    focusedButton = -1;
    focusedPage.clear();
}

UiAction CampaignMenu::UpdateTitle(double realDeltaTime)
{
    if (!std::isfinite(realDeltaTime) || realDeltaTime <= 0.0) return UiAction::None;
    const auto dt = static_cast<float>(realDeltaTime);
    titleTime += dt;
    titleIntroTime = std::min(TitleIntroSeconds, titleIntroTime + dt);
    const int focus = focusedPage == L"AEGIS" ? focusedButton : 0;
    const float blend = 1.f - std::exp(-14.f * dt);
    for (int i = 0; i < static_cast<int>(titleGlow.size()); ++i)
    {
        const float target = i == focus ? (i == hoveredTitleButton ? 1.f : .58f) : 0.f;
        titleGlow[i] += (target - titleGlow[i]) * blend;
    }
    if (pendingTitleAction == UiAction::None) return UiAction::None;
    titlePressRemaining = std::max(0.f, titlePressRemaining - dt);
    if (titlePressRemaining > 0.f) return UiAction::None;
    const UiAction action = pendingTitleAction;
    pendingTitleAction = UiAction::None;
    pressedTitleButton = -1;
    return action;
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
    if (page.titleArt || page.entryArt)
    {
        int framebufferWidth{}, framebufferHeight{};
        glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
        const float artAspect = page.titleArt ? TitleAspect : entryAspect;
        const auto scale = ArtScale(framebufferWidth, framebufferHeight, artAspect);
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
    const bool up = glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS ||
                    (page.titleArt && glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS);
    const bool down = glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS ||
                      (page.titleArt && glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS);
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
    if (!page.titleArt || !active)
        hoveredTitleButton = -1;
    if (active && pendingTitleAction == UiAction::None)
    {
        if (page.titleArt && previousMouse != glm::vec2(mouseX, mouseY))
        {
            hoveredTitleButton = -1;
            for (int i = 0; i < static_cast<int>(page.buttons.size()); ++i)
            {
                if (page.buttons[i].enabled && page.buttons[i].Contains(mouseX, mouseY))
                {
                    hoveredTitleButton = focusedButton = i;
                    titleIntroTime = TitleIntroSeconds;
                }
            }
        }
        const bool previous = (up && !upHeld) || (tab && !tabHeld && shift);
        const bool next = (down && !downHeld) || (tab && !tabHeld && !shift);
        if ((previous || next) && focusedButton >= 0)
        {
            if (page.titleArt) titleIntroTime = TitleIntroSeconds;
            hoveredTitleButton = -1;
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
        // 표시하는 글자보다 넓은 버튼 영역을 둔다.
        page.buttons = {
            {UiAction::Start,   L"게임 시작", 621, 599, 111, 57},
            {UiAction::Help,    L"조작 안내", 744, 599, 111, 57},
            {UiAction::Quit,    L"게임 종료", 867, 599, 111, 57},
            {UiAction::Credits, L"제작·출처",  21, 698, 113, 46},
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
            page.entryArt = true;
            page.title = L"작전 준비";
            page.body = L"시설 내부의 AI 코어를 무력화하세요.";
            page.buttons = {
                {UiAction::Advance, L"작전 진입", 610, 350, 358, 80, true},
                {UiAction::Analyze, L"드론 분석", 610, 448, 358, 80, true},
            };
            page.footer = L"↑↓ / Tab 선택    Enter 확인    Esc 메뉴";
        }
        break;
    }
    return page;
}

} // namespace aegis
