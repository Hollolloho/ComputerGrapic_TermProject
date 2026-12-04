#pragma once

#include "campaign_flow.h"
#include "gameplay/ui/korean_ui.h"

struct GLFWwindow;

namespace aegis
{
// 메뉴 문구, 버튼 입력과 한글 화면 표시를 담당한다.
class CampaignMenu
{
public:
    bool Init(const std::filesystem::path& projectDirectory);
    UiPage Page(const CampaignFlow& flow, const GameSettings& settings) const;
    UiAction SampleInput(GLFWwindow* window, bool active, const UiPage& page, GameSettings& settings, bool& consumed);
    UiAction UpdateTitle(double realDeltaTime);
    void Draw(const UiPage& page, int width, int height) const;
    void Clear();

    void ShowCredits(bool show) { showCredits = show; }
    bool CreditsVisible() const { return showCredits; }
    void FocusSettings();
    void RestoreFocus(const UiPage& page, UiAction action);

private:
    void DrawTitle(const UiPage& page, int width, int height) const;

    mutable KoreanUi ui;
    GLuint titleWordmark{};
    GLuint titleProgram{};
    GLuint titleVao{};
    GLint titleClipTransformLocation{-1};
    GLint titleIntroTimeLocation{-1};
    GLint titleAspectLocation{-1};
    float titleIntroTime{};
    int pressedTitleButton{-1};
    float titlePressRemaining{};
    UiAction pendingTitleAction{UiAction::None};
    bool showCredits{};
    bool mouseHeld{};
    bool enterHeld{};
    bool upHeld{}, downHeld{}, tabHeld{};
    bool leftHeld{}, rightHeld{};
    int draggingSlider{-1};
    int pressedButton{-1};
    int focusedButton{-1};
    std::wstring focusedPage;
    float mouseX{};
    float mouseY{};
};
} // namespace aegis
