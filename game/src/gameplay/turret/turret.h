#pragma once

#include "fixed_turret.h"
#include "gameplay/rendering/mesh_renderer.h"
#include <array>

namespace aegis
{
struct TurretFireSettings;

class Turret
{
public:
    // fireSettings가 있으면 쏜 포신의 반동과 열기를 그린다. 없으면 포신은 고정된다.
    bool Init(const std::filesystem::path& root, combat::TurretType type,
              const TurretFireSettings* fireSettings = nullptr);
    void Draw(const glm::mat4& viewProjection, const glm::vec3& eye,
              const combat::FixedTurret& turret, float debrisAge = -1.f, float light = 1.f) const;
    void Clear();

private:
    // 빨간 센서 발광 배율. 경고 진행에 따라 밝아지며 깜빡이고, 쏜 순간 번쩍인다.
    float SensorGlow(const combat::FixedTurret& turret) const;

    struct TurretMesh
    {
        DrawMesh mesh;
        int group{};
        int piece{};
        bool weapon{};
    };
    std::vector<TurretMesh> meshes;
    std::array<GLuint, 4> textures{};
    GLuint program{};
    GLint transformLocation{-1}, modelLocation{-1}, eyeLocation{-1}, warningLocation{-1}, colorLocation{-1};
    GLint heatColorLocation{-1}, heatCenterLocation{-1}, heatRadiusLocation{-1}, lightLocation{-1};
    const TurretFireSettings* fire{};
};
} // namespace aegis
