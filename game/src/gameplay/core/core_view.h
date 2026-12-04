#pragma once

#include "gameplay/rendering/mesh_renderer.h"
#include <array>
#include <glm/vec3.hpp>

namespace aegis
{
// 코어 자기장 바닥 고리의 색. 작동(파동) 고리는 바닥 전기 연출(BossEmGround)과 함께 보이므로 줄이거나 끌 수 있다.
struct CoreRingSettings
{
    glm::vec3 warningColor; // 경고 단계 고리
    glm::vec3 pulseColor; // 파동 단계 고리
    float pulseBrightness; // 파동 고리 색에 곱하는 배율(1이면 그대로)
    bool showPulseRing; // false면 파동 단계 고리를 그리지 않는다
};

inline const CoreRingSettings CoreRing{{1.f, .25f, .025f}, {1.f, .03f, .12f}, 1.f, true};

class CoreView
{
public:
    bool Init(const std::filesystem::path& root);
    // 자력 단계는 0=꺼짐, 1=경고, 2=작동이다.
    void Draw(const glm::mat4& viewProjection, const glm::vec3& eye, bool coreAlive,
              int magneticStage, float phaseProgress, float fieldRadius) const;
    void Clear();

private:
    struct Triangle
    {
        glm::vec3 center;
        std::array<unsigned int, 3> indices;
    };
    struct CoreMesh
    {
        DrawMesh mesh;
        glm::vec3 emission{};
        glm::vec3 center{};
        float opacity{1};
        std::vector<Triangle> triangles;
    };

    bool LoadPart(const std::filesystem::path& path, std::vector<CoreMesh>& meshes, bool transparent);
    void DrawPart(const std::vector<CoreMesh>& meshes, const glm::mat4& model, int layer,
                  float power) const;

    std::vector<CoreMesh> structure, hologram, glass;
    DrawMesh ring;
    GLuint program{};
    GLint transformLocation{-1}, modelLocation{-1}, eyeLocation{-1}, colorLocation{-1};
    GLint emissionLocation{-1}, metallicLocation{-1}, roughnessLocation{-1}, opacityLocation{-1};
    GLint layerLocation{-1}, powerLocation{-1};
};
} // namespace aegis
