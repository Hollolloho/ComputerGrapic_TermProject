#pragma once
#include <GL/glew.h>
#include <cstdint>
#include <filesystem>
#include <string>
#include <glm/glm.hpp>
#include <vector>
#include <utility>

namespace aegis
{
enum class UiAction
{
    None,
    Start,
    Help,
    Credits,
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

    bool Contains(float px, float py) const
    {
        return px >= x && px <= x + width && py >= y && py <= y + height;
    }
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
