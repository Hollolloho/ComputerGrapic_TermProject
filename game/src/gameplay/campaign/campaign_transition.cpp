#include "campaign_transition.h"
#include "loader/Shader.h"
#include <algorithm>
#include <cmath>
#include <glm/gtc/type_ptr.hpp>

namespace aegis
{
bool CampaignTransition::Init(const std::filesystem::path& shaders)
{
    Clear();
    program = LoadShaderProgram(shaders / "ui.vert", shaders / "campaign_transition.frag");
    if (!program) return false;
    const auto transformLocation = glGetUniformLocation(program, "clipTransform");
    const auto frameLocation = glGetUniformLocation(program, "sceneFrame");
    progressLocation = glGetUniformLocation(program, "progress");
    imageLocation = glGetUniformLocation(program, "useImage");
    if (transformLocation < 0 || frameLocation < 0 || progressLocation < 0 || imageLocation < 0)
        return false;

    glUseProgram(program);
    const glm::mat4 transform(1.f);
    glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
    glUniform1i(frameLocation, 0);
    glUseProgram(0);
    glGenVertexArrays(1, &vao);
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);
    return vao && texture;
}

void CampaignTransition::Begin(UiAction next)
{
    action = next;
    elapsed = 0.0;
    capturedSide = -1;
}

UiAction CampaignTransition::Update(double seconds)
{
    if (!Active() || !std::isfinite(seconds) || seconds <= 0.0) return UiAction::None;
    const double previous = elapsed;
    elapsed = std::min(Duration, elapsed + seconds);
    // 가까운 문틀이 화면을 가리는 동안 장면을 넘긴다.
    const auto next = previous < PassDoor && elapsed >= PassDoor ? action : UiAction::None;
    if (elapsed >= Duration) action = UiAction::None;
    return next;
}

float CampaignTransition::WalkProgress() const
{
    return static_cast<float>(glm::smoothstep(PassDoor, Duration, elapsed));
}

bool CampaignTransition::NeedsCapture(int width, int height) const
{
    return !EnteringCorridor() && (capturedSide != (Leaving() ? 0 : 1) ||
                                  textureWidth != width || textureHeight != height);
}

void CampaignTransition::Capture(int width, int height) const
{
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    // 정지 배경은 한 장씩 보관하고 이동은 셰이더에서 그린다.
    if (width != textureWidth || height != textureHeight)
        glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, 0, 0, width, height, 0);
    else
        glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, width, height);
    glBindTexture(GL_TEXTURE_2D, 0);
    textureWidth = width;
    textureHeight = height;
    capturedSide = Leaving() ? 0 : 1;
}

void CampaignTransition::Draw(int width, int height) const
{
    const bool useImage = !EnteringCorridor() && capturedSide == (Leaving() ? 0 : 1) &&
                          width == textureWidth && height == textureHeight;
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glUseProgram(program);
    glUniform1f(progressLocation, static_cast<float>(elapsed / Duration));
    glUniform1i(imageLocation, useImage);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

void CampaignTransition::Clear()
{
    if (texture) glDeleteTextures(1, &texture);
    if (vao) glDeleteVertexArrays(1, &vao);
    if (program) glDeleteProgram(program);
    texture = vao = program = 0;
    progressLocation = imageLocation = -1;
    textureWidth = textureHeight = 0;
    Begin(UiAction::None);
}
} // namespace aegis
