#pragma once

#include "campaign_flow.h"
#include "gameplay/ui/korean_ui.h"
#include <array>

struct GLFWwindow;

namespace aegis
{
// 메뉴 문구, 버튼 입력과 한글 화면 표시를 담당한다.
class CampaignMenu
{
public:
    bool Init(const std::filesystem::path& projectDirectory);
    UiPage Page(const CampaignFlow& flow) const;
    UiAction SampleInput(GLFWwindow* window, bool active, const UiPage& page, bool& consumed);
    UiAction UpdateTitle(double realDeltaTime);
    void Draw(const UiPage& page, int width, int height, float opacity = 1.f) const;
    void DrawEntryBackground(int width, int height) const;
    void Clear();

    void ShowCredits(bool show) { showCredits = show; }
    bool CreditsVisible() const { return showCredits; }

private:
    void DrawTitle(const UiPage& page, int width, int height, float opacity) const;

    mutable KoreanUi ui;
    GLuint titleTexture{};
    GLuint titleWordmark{};
    GLuint titleProgram{};
    GLuint titleVao{};
    GLuint entryProgram{};
    GLuint entryTexture{};
    GLint entryTransformLocation{-1};
    float entryAspect{16.f / 9.f};
    float titleTime{};
    float titleIntroTime{};
    std::array<float, 4> titleGlow{.58f, 0.f, 0.f, 0.f};
    int hoveredTitleButton{-1};
    int pressedTitleButton{-1};
    float titlePressRemaining{};
    UiAction pendingTitleAction{UiAction::None};
    bool showCredits{};
    bool mouseHeld{};
    bool enterHeld{};
    bool upHeld{}, downHeld{}, tabHeld{};
    int focusedButton{-1};
    std::wstring focusedPage;
    float mouseX{};
    float mouseY{};
};
} // namespace aegis
