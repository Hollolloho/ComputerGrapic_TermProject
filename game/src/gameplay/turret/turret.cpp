#include "turret.h"
#include "gameplay/effects/destruction_effects.h"
#include "gameplay/effects/turret_fire_effect.h"
#include "loader/Shader.h"
#include "loader/Texture.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>

namespace aegis
{
bool Turret::Init(const std::filesystem::path& root, combat::TurretType type,
                  const TurretFireSettings* fireSettings)
{
    Clear();
    fire = fireSettings;
    program = LoadShaderProgram(root / "shaders/turret_model.vert", root / "shaders/turret_model.frag");
    if (!program)
    {
        return false;
    }
    transformLocation = glGetUniformLocation(program, "uTransform");
    modelLocation = glGetUniformLocation(program, "uModel");
    eyeLocation = glGetUniformLocation(program, "uEye");
    warningLocation = glGetUniformLocation(program, "uWarning");
    colorLocation = glGetUniformLocation(program, "uMaterialColor");
    heatColorLocation = glGetUniformLocation(program, "uHeatColor");
    heatCenterLocation = glGetUniformLocation(program, "uHeatCenter");
    heatRadiusLocation = glGetUniformLocation(program, "uHeatRadius");
    lightLocation = glGetUniformLocation(program, "uLight");
    opacityLocation = glGetUniformLocation(program, "uOpacity");
    if (colorLocation < 0 || transformLocation < 0 || modelLocation < 0 || eyeLocation < 0 || warningLocation < 0 ||
        heatColorLocation < 0 || heatCenterLocation < 0 || heatRadiusLocation < 0 || lightLocation < 0 ||
        opacityLocation < 0)
    {
        std::cerr << "Turret shader uniforms are missing\n";
        Clear();
        return false;
    }
    const std::string modelName = type == combat::TurretType::Twin ? "Twin" : "Single_C";
    const auto directory = root / "asset/AEGIS_Turrets" / modelName;
    ModelData data;
    std::string error;
    if (!LoadModel(directory / (modelName + ".obj"), data, error))
    {
        std::cerr << error << '\n';
        Clear();
        return false;
    }
    for (const auto& source : data.meshes)
    {
        if (type == combat::TurretType::SingleC && !source.hasUvs)
        {
            std::cerr << "Single_C mesh has no UV coordinates: " << source.name << '\n';
            Clear();
            return false;
        }
        auto& draw = meshes.emplace_back();
        if (!draw.mesh.Upload(source, data.materials.at(source.materialIndex)))
        {
            Clear();
            return false;
        }
        auto minimum = source.vertices.front().position;
        auto maximum = minimum;
        for (const auto& vertex : source.vertices)
        {
            minimum = glm::min(minimum, vertex.position);
            maximum = glm::max(maximum, vertex.position);
        }
        draw.center = (minimum + maximum) * .5f;
        draw.halfSize = (maximum - minimum) * .5f;
        const auto& name = source.name;
        draw.weapon = name.find("Barrel") != std::string::npos ||
                      name.find("Bore") != std::string::npos || name.find("Mantlet") != std::string::npos;
        const bool rotatesOnX = draw.weapon || name.find("Exposed_core") != std::string::npos;
        const bool base = name.find("Foundation") != std::string::npos ||
                          name.find("Lower_core") != std::string::npos ||
                          name.find("Anchor") != std::string::npos || name.find("Slope") != std::string::npos ||
                          name.find("Upper_base") != std::string::npos || name.find("Bearing") != std::string::npos;
        draw.group = base ? 0 : (rotatesOnX ? 2 : 1);
        // 게임으로 가져올 때 X축이 반전되므로 OBJ 음수 X 쪽이 두 번째 포신이다.
        if (draw.weapon && type == combat::TurretType::Twin && source.vertices.front().position.x < 0)
            draw.barrel = 1;
    }

    glUseProgram(program);
    glUniform1i(glGetUniformLocation(program, "uTextured"), type == combat::TurretType::SingleC);
    glUseProgram(0);
    if (type == combat::TurretType::Twin)
    {
        return !meshes.empty();
    }
    const std::array<const char*, 4> files{"BaseColor.png", "Normal.png", "Metallic.png", "Roughness.png"};
    const std::array<const char*, 4> samplers{"uBaseColorMap", "uNormalMap", "uMetallicMap", "uRoughnessMap"};
    glUseProgram(program);
    for (std::size_t i = 0; i < textures.size(); ++i)
    {
        textures[i] = LoadPngTexture(directory / files[i], i == 0, GL_CLAMP_TO_EDGE);
        const GLint sampler = glGetUniformLocation(program, samplers[i]);
        if (!textures[i] || sampler < 0)
        {
            std::cerr << "Cannot initialize Single_C map: " << files[i] << '\n';
            Clear();
            return false;
        }
        glUniform1i(sampler, static_cast<GLint>(i));
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
    std::cout << "Single_C: meshes=" << meshes.size() << " textures=" << textures.size() << '\n';
    return !meshes.empty();
}

float Turret::SensorGlow(const combat::FixedTurret& turret) const
{
    const auto phase = turret.Phase();
    if (!fire)
        return phase == combat::TurretPhase::Warning || phase == combat::TurretPhase::Firing ? 1.f : 0.f;
    float glow = 0.f;
    if (phase == combat::TurretPhase::Warning)
    {
        // 議곗????쒖옉?섎㈃ ?대몼寃?耳쒖졇 ?먯젏 諛앹븘吏怨? ?앹쑝濡?媛덉닔濡?鍮좊Ⅴ寃?源쒕묀?몃떎.
        const float progress = turret.WarningProgress();
        const float elapsed = progress * combat::TurretAim.warningSeconds;
        const float blink = .5f + .5f * std::cos(6.2831853f * fire->warningBlinkRate * elapsed * (1.f + progress));
        glow = (fire->warningMin + (1.f - fire->warningMin) * progress) * (1.f - fire->warningBlinkDepth * blink);
    }
    else if (phase == combat::TurretPhase::Firing)
    {
        glow = 1.f;
    }
    // ???쒓컙 ?쇱꽌媛 踰덉찉?몃떎.
    const float age = std::min(turret.ShotAge(0), turret.ShotAge(1));
    if (age < fire->fireFlashTime)
        glow += fire->fireFlashStrength * (1.f - age / fire->fireFlashTime);
    return glow;
}

std::array<glm::mat4, 5> Turret::Transforms(const combat::FixedTurret& turret) const
{
    // OBJ의 좌표를 게임 좌표 (-x, z, y)로 바꾼다.
    const auto turn = glm::rotate(glm::mat4(1), glm::radians(180.0f), glm::vec3(0, 1, 0));
    const auto axes = glm::rotate(turn, glm::radians(-90.0f), glm::vec3(1, 0, 0));
    const glm::vec3 pivotOffset(0, -1.62f, 0);
    const auto base = glm::translate(glm::mat4(1), turret.Position()) * axes;
    const auto head = turret.HeadTransform() * axes;
    const auto barrel = glm::translate(turret.BarrelTransform(), pivotOffset) * axes;
    std::array<glm::mat4, 5> transforms{base, head, barrel, barrel, barrel};
    if (fire)
    {
        for (int i = 0; i < 2; ++i)
            transforms[3 + i] = glm::translate(RecoiledBarrel(turret, i, *fire), pivotOffset) * axes;
    }
    return transforms;
}

int Turret::TransformIndex(const TurretMesh& mesh) const
{
    return mesh.weapon ? 3 + mesh.barrel : mesh.group;
}

void Turret::BreakApart(const combat::FixedTurret& turret, combat::EnemyDebris& debris) const
{
    const auto transforms = Transforms(turret);
    debris.pieces.resize(meshes.size());
    for (std::size_t i = 0; i < meshes.size(); ++i)
    {
        const auto& mesh = meshes[i];
        auto& piece = debris.pieces[i];
        if (mesh.weapon && !turret.HasBarrels())
        {
            piece.alpha = 0;
            continue;
        }
        const auto& model = transforms[TransformIndex(mesh)];
        piece.position = glm::vec3(model * glm::vec4(mesh.center, 1));
        piece.rotation = glm::mat4(glm::mat3(model));
        piece.localModel = glm::translate(glm::mat4(1), -mesh.center);
        piece.halfSize = mesh.halfSize;

        const float angle = static_cast<float>(i) * 2.39996323f;
        glm::vec3 outward = piece.position - turret.Position();
        outward.y = 0;
        const float force = mesh.group == 0 ? .65f : 1.f;
        piece.velocity = (outward * 1.5f + glm::vec3(std::cos(angle) * .9f,
            1.4f + .2f * static_cast<float>(i % 3), std::sin(angle) * .9f)) * force;
        piece.spin = 1.7f + .35f * static_cast<float>(i % 6);
    }
}

void Turret::BeginDraw(const glm::vec3& eye, float glow, float light) const
{
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glUseProgram(program);
    glUniform3fv(eyeLocation, 1, glm::value_ptr(eye));
    glUniform1f(heatRadiusLocation, fire ? fire->heatRadius : .001f);
    glUniform1f(warningLocation, glow);
    glUniform1f(lightLocation, light);
    for (std::size_t i = 0; i < textures.size(); ++i)
    {
        glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(i));
        glBindTexture(GL_TEXTURE_2D, textures[i]);
    }
}

void Turret::DrawMeshPart(const TurretMesh& part, const glm::mat4& viewProjection,
                          const glm::mat4& model, float opacity) const
{
    glUniform3fv(colorLocation, 1, glm::value_ptr(part.mesh.baseColor));
    glUniform1f(opacityLocation, opacity);
    const auto transform = viewProjection * model;
    glUniformMatrix4fv(modelLocation, 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(transformLocation, 1, GL_FALSE, glm::value_ptr(transform));
    part.mesh.Draw();
}

void Turret::Draw(const glm::mat4& viewProjection, const glm::vec3& eye,
                  const combat::FixedTurret& turret, float light) const
{
    if (!program || !turret.Alive()) return;
    const auto transforms = Transforms(turret);
    glDisable(GL_BLEND);
    BeginDraw(eye, SensorGlow(turret), light);
    for (const auto& mesh : meshes)
    {
        if (mesh.weapon && !turret.HasBarrels()) continue;
        glm::vec3 heat(0);
        if (mesh.weapon && fire)
        {
            heat = fire->heatColor * fire->heatStrength * TurretHeat(*fire, turret.ShotAge(mesh.barrel));
            const auto center = RecoiledMuzzle(turret, mesh.barrel, *fire);
            glUniform3fv(heatCenterLocation, 1, glm::value_ptr(center));
        }
        glUniform3fv(heatColorLocation, 1, glm::value_ptr(heat));
        DrawMeshPart(mesh, viewProjection, transforms[TransformIndex(mesh)], 1.f);
    }
    EndDraw();
}

void Turret::DrawDebris(const glm::mat4& viewProjection, const glm::vec3& eye,
                        const combat::EnemyDebris& debris) const
{
    if (!program || !debris.active) return;
    struct VisiblePiece { std::size_t index; float depth; };
    std::vector<VisiblePiece> order;
    order.reserve(debris.pieces.size());
    for (std::size_t i = 0; i < debris.pieces.size(); ++i)
    {
        const auto& piece = debris.pieces[i];
        if (piece.alpha > 0)
            order.push_back({i, (viewProjection * glm::vec4(piece.position, 1)).w});
    }
    std::sort(order.begin(), order.end(), [](const VisiblePiece& a, const VisiblePiece& b) {
        return a.depth > b.depth;
    });

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    BeginDraw(eye, 0, 1);
    glUniform3f(heatColorLocation, 0, 0, 0);
    for (const auto& visible : order)
    {
        const auto& piece = debris.pieces[visible.index];
        DrawMeshPart(meshes[visible.index], viewProjection, combat::DestructionEffects::PieceTransform(piece), piece.alpha);
    }
    EndDraw();
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void Turret::EndDraw() const
{
    glBindVertexArray(0);
    glUseProgram(0);
    for (std::size_t i = 0; i < textures.size(); ++i)
    {
        glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(i));
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    glActiveTexture(GL_TEXTURE0);
}

void Turret::Clear()
{
    for (auto& draw : meshes)
    {
        draw.mesh.Clear();
    }
    meshes.clear();
    glDeleteTextures(static_cast<GLsizei>(textures.size()), textures.data());
    textures.fill(0);
    if (program)
    {
        glDeleteProgram(program);
        program = 0;
    }
}
} // namespace aegis
