#include "hangar_view.h"
#include "campaign_layout.generated.h"
#include "loader/Shader.h"
#include "loader/Texture.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cmath>
#include <iostream>

namespace aegis
{
bool HangarView::Init(const std::filesystem::path& root)
{
    Clear();
    program = LoadShaderProgram(root / "shaders/hangar.vert", root / "shaders/hangar.frag");
    doorTexture = LoadPngTexture(root / "asset/entry_room/runtime/blast_door.png", true, GL_CLAMP_TO_EDGE);
    surfaceTexture = LoadPngTexture(root / "asset/entry_room/runtime/hangar_metal.png", true, GL_REPEAT);
    concreteTexture = LoadPngTexture(root / "asset/entry_room/runtime/quarantine_concrete.png", true, GL_REPEAT);
    if (!program || !doorTexture || !surfaceTexture || !concreteTexture)
        return false;

    transform = glGetUniformLocation(program, "transform");
    model = glGetUniformLocation(program, "model");
    mode = glGetUniformLocation(program, "mode");
    tint = glGetUniformLocation(program, "tint");
    emission = glGetUniformLocation(program, "emission");
    material = glGetUniformLocation(program, "material");
    eyePosition = glGetUniformLocation(program, "eyePosition");
    gateProgress = glGetUniformLocation(program, "gateProgress");
    timeLocation = glGetUniformLocation(program, "time");
    const auto doorSampler = glGetUniformLocation(program, "doorTexture");
    const auto surfaceSampler = glGetUniformLocation(program, "surfaceTexture");
    const auto concreteSampler = glGetUniformLocation(program, "concreteTexture");
    if (transform < 0 || model < 0 || mode < 0 || tint < 0 || emission < 0 || material < 0 ||
        eyePosition < 0 || gateProgress < 0 || timeLocation < 0 || doorSampler < 0 ||
        surfaceSampler < 0 || concreteSampler < 0)
        return false;

    glUseProgram(program);
    glUniform1i(doorSampler, 0);
    glUniform1i(surfaceSampler, 0);
    glUniform1i(concreteSampler, 1);
    glUseProgram(0);
    glGenVertexArrays(1, &quadVao);
    return quadVao != 0 && LoadRoom(root / campaign_asset::entryMesh);
}

bool HangarView::LoadRoom(const std::filesystem::path& file)
{
    ModelData source;
    std::string error;
    if (!LoadModel(file, source, error))
    {
        std::cerr << error << '\n';
        return false;
    }

    for (const auto& mesh : source.meshes)
    {
        if (mesh.materialIndex >= source.materials.size())
            return false;
        const auto& surface = source.materials[mesh.materialIndex];
        auto& draw = room.emplace_back();
        if (!draw.mesh.Upload(mesh, surface))
            return false;
        draw.emission = surface.emissive;
        if (surface.name.starts_with("concrete"))
            draw.material = 1;
        else if (surface.name == "gate_signal")
            draw.material = 2;
        else if (surface.name == "worklight")
            draw.material = 3;
    }
    return !room.empty();
}

void HangarView::Update(float seconds)
{
    if (std::isfinite(seconds) && seconds > 0.f)
        time = std::fmod(time + seconds, 24.f);
}

void HangarView::Draw(const glm::mat4& scene, const glm::vec3& eye, const CampaignDoor& door) const
{
    glUseProgram(program);
    glUniform3fv(eyePosition, 1, glm::value_ptr(eye));
    glUniform1f(timeLocation, time);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, surfaceTexture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, concreteTexture);
    glUniform1f(gateProgress, door.Progress());
    glUniform1i(mode, 0);
    // 경계에서 서로 닿는 두 바닥 면을 1mm 띄워 깜빡임을 방지한다.
    const auto roomModel = glm::translate(glm::mat4(1), glm::vec3(0, -.001f, 0));
    glUniformMatrix4fv(model, 1, GL_FALSE, glm::value_ptr(roomModel));
    glUniformMatrix4fv(transform, 1, GL_FALSE, glm::value_ptr(scene * roomModel));
    for (const auto& part : room)
    {
        glUniform3fv(tint, 1, glm::value_ptr(part.mesh.baseColor));
        glUniform3fv(emission, 1, glm::value_ptr(part.emission));
        glUniform1i(material, part.material);
        part.mesh.Draw();
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);

    if (door.State() != DoorState::Open)
        DrawDoorFace(scene, door);
    glBindTexture(GL_TEXTURE_2D, 0);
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
    for (auto& part : room)
        part.mesh.Clear();
    room.clear();
    if (quadVao) glDeleteVertexArrays(1, &quadVao);
    if (doorTexture) glDeleteTextures(1, &doorTexture);
    if (surfaceTexture) glDeleteTextures(1, &surfaceTexture);
    if (concreteTexture) glDeleteTextures(1, &concreteTexture);
    if (program) glDeleteProgram(program);
    program = doorTexture = surfaceTexture = concreteTexture = quadVao = 0;
    time = 0.f;
}
} // namespace aegis
