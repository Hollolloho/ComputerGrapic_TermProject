#pragma once
#include <GL/glew.h>
#include <cstdint>
#include <filesystem>
#include <string>
#include <glm/glm.hpp>
#include <vector>
#include <utility>
#include "gameplay/settings/game_settings.h"

namespace aegis
{
enum class UiAction
{
    None,
    Start,
    Help,
    Credits,
    Settings,
    SettingsBack,
    ResetDefaults,
    Title,
    Advance,
    Analyze,
    Resume,
    Retry,
    Restart,
    Quit
};

struct UiButton
{
    UiAction action;
    std::wstring label;
    float x{};
    float y{};
    float width{};
    float height{};
    bool enabled{true};
    GameSetting setting{GameSetting::Count};
    float value{};

    bool IsSetting() const { return setting != GameSetting::Count; }
    bool IsSlider() const { return IsSetting() && setting != GameSetting::Resolution; }
    float TrackLeft() const { return x + width * .47f; }
    float TrackWidth() const { return width * .34f; }
    float RightArrowX() const { return x + width * .88f; }
    float ArrowWidth() const { return width * .09f; }

    int ArrowDirection(float px) const
    {
        if (px >= TrackLeft() && px <= TrackLeft() + ArrowWidth())
            return -1;
        if (px >= RightArrowX() && px <= RightArrowX() + ArrowWidth())
            return 1;
        return 0;
    }

    bool Contains(float px, float py) const
    {
        return px >= x && px <= x + width && py >= y && py <= y + height;
    }
};

// 기존 메뉴의 논리 페이지 안에서 안전 여백과 행 간격을 잡는다.
struct SettingsLayout
{
    static constexpr float PageWidth = 1024.f, PageHeight = 768.f;
    static constexpr float PanelX = PageWidth * .18f, PanelY = PageHeight * .15f;
    static constexpr float PanelWidth = PageWidth * .64f, PanelHeight = PageHeight * .72f;
    static constexpr float Left = PageWidth * .213f, Width = PageWidth * .574f;
    static constexpr float TitleY = PageHeight * .177f, NoticeY = PageHeight * .275f;
    static constexpr float RowY = PageHeight * .325f, RowGap = PageHeight * .088f;
    static constexpr float RowHeight = PageHeight * .073f;
    static constexpr float ButtonY = PageHeight * .70f, ButtonHeight = PageHeight * .063f;
    static constexpr float WarningY = PageHeight * .775f, FooterY = PageHeight * .813f;
};

struct UiPage
{
    std::wstring title, body, footer;
    std::wstring status, warning, timeStatus;
    int health{100};
    bool danger{};
    bool panel{true};
    bool sign{};
    std::vector<UiButton> buttons;
    std::wstring counters, prompt;
    int focus{-1}, pressed{-1};
    bool titleArt{};
    bool entryMenu{};
    bool analysisMenu{};
    bool settingsMenu{};
};

class KoreanUi
{
public:
    bool Init(const std::filesystem::path& shaderDirectory = "shaders");
    void Draw(const UiPage& page, int width, int height, float mouseX, float mouseY,
              const glm::mat4& transform = glm::mat4(1.f), float opacity = 1.f);
    void DrawWorld(const std::wstring& title, const std::wstring& body, const glm::mat4& viewProjection,
                   const glm::vec3& position, const glm::vec2& size);
    void Clear();
    static UiAction Hit(const UiPage& page, float x, float y, bool& consumed);

private:
    void DrawTexture(const glm::mat4& transform, float opacity = 1.f) const;
    void ClearCanvas();
    enum class UiRegion { Full, Time, Equipment, Warning, Prompt };
    bool Rasterize(const UiPage& page, int width, int height, int hover, UiRegion part);
    GLuint program{};
    GLuint texture{};
    GLuint vao{};
    GLint clipTransformLocation{-1};
    GLint opacityLocation{-1};
    std::wstring cacheKey;
    std::wstring cachedTimeStatus;
    UiPage cachedPage;
    int textureWidth{}, textureHeight{};
    void* canvasDc{};
    void* canvasBitmap{};
    void* canvasOldBitmap{};
    void* canvasPixels{};
    int canvasWidth{}, canvasHeight{};
    std::vector<std::pair<std::wstring, void*>> fonts;
    std::vector<std::uint32_t> uploadRows; // 부분 갱신을 올릴 때 다시 쓰는 버퍼
};
} // namespace aegis
