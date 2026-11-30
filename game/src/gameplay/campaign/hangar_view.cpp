#include "hangar_view.h"
#include "loader/Shader.h"
#include "loader/Texture.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace aegis
{
bool HangarView::Init(const std::filesystem::path& root)
{
    Clear();
    program = LoadShaderProgram(root / "shaders/hangar.vert", root / "shaders/hangar.frag");
    doorTexture = LoadPngTexture(root / "asset/entry_room/runtime/blast_door.png", true, GL_CLAMP_TO_EDGE);
    if (!program || !doorTexture)
        return false;

    transform = glGetUniformLocation(program, "transform");
    model = glGetUniformLocation(program, "model");
    mode = glGetUniformLocation(program, "mode");
    tint = glGetUniformLocation(program, "tint");
    eyePosition = glGetUniformLocation(program, "eyePosition");
    gateOpen = glGetUniformLocation(program, "gateOpen");
    const auto texture = glGetUniformLocation(program, "doorTexture");
    if (transform < 0 || model < 0 || mode < 0 || tint < 0 || eyePosition < 0 || gateOpen < 0 || texture < 0)
        return false;

    glUseProgram(program);
    glUniform1i(texture, 0);
    glUseProgram(0);
    glGenVertexArrays(1, &quadVao);
    return quadVao != 0;
}

void HangarView::Draw(const std::vector<DrawMesh>& room, const glm::mat4& scene,
                      const glm::vec3& eye, const CampaignDoor& door) const
{
    glUseProgram(program);
    glUniform3fv(eyePosition, 1, glm::value_ptr(eye));
    glUniform1i(gateOpen, door.State() == DoorState::Open);
    glUniform1i(mode, 0);
    // 경계에서 서로 닿는 두 바닥 면을 1mm 띄워 깜빡임을 방지한다.
    const auto roomModel = glm::translate(glm::mat4(1), glm::vec3(0, -.001f, 0));
    glUniformMatrix4fv(model, 1, GL_FALSE, glm::value_ptr(roomModel));
    glUniformMatrix4fv(transform, 1, GL_FALSE, glm::value_ptr(scene * roomModel));
    for (const auto& mesh : room)
    {
        glUniform3fv(tint, 1, glm::value_ptr(mesh.baseColor));
        mesh.Draw();
    }

    if (door.State() != DoorState::Open)
        DrawDoorFace(scene, door);
    glBindVertexArray(0);
    glUseProgram(0);
}

void HangarView::DrawDoorFace(const glm::mat4& scene, const CampaignDoor& door) const
{
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, doorTexture);
    glBindVertexArray(quadVao);
    for (const int side : {-1, 1})
    {
        // 외장을 좌우 문짝에 따로 붙여 문짝의 원래 행렬을 따라 움직인다.
        const auto panel = door.PanelModel(side);
        glUniform1i(mode, side < 0 ? 1 : 2);
        glUniformMatrix4fv(model, 1, GL_FALSE, glm::value_ptr(panel));
        glUniformMatrix4fv(transform, 1, GL_FALSE, glm::value_ptr(scene * panel));
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }
    glBindTexture(GL_TEXTURE_2D, 0);
}

void HangarView::Clear()
{
    if (quadVao) glDeleteVertexArrays(1, &quadVao);
    if (doorTexture) glDeleteTextures(1, &doorTexture);
    if (program) glDeleteProgram(program);
    program = doorTexture = quadVao = 0;
}
} // namespace aegis
