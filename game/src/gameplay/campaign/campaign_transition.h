#pragma once

#include "gameplay/ui/korean_ui.h"

namespace aegis
{
class CampaignTransition
{
public:
    bool Init(const std::filesystem::path& shaders);
    void Begin(UiAction next);
    UiAction Update(double seconds);
    bool Active() const { return action != UiAction::None; }
    bool Leaving() const { return elapsed < PassDoor; }
    bool EnteringCorridor() const { return action == UiAction::Advance && !Leaving(); }
    float WalkProgress() const;
    bool ShowUi() const { return elapsed >= .84; }
    bool NeedsCapture(int width, int height) const;
    void Capture(int width, int height) const;
    void Draw(int width, int height) const;
    void Clear();

private:
    static constexpr double PassDoor = .50;
    static constexpr double Duration = 1.0;
    UiAction action{UiAction::None};
    double elapsed{};
    GLuint program{}, vao{}, texture{};
    GLint progressLocation{-1}, imageLocation{-1};
    mutable int textureWidth{}, textureHeight{};
    mutable int capturedSide{-1};
};
} // namespace aegis
