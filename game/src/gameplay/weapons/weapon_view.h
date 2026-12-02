#pragma once

#include "gameplay/effects/muzzle_effect.h"
#include "gameplay/rendering/atlas_model.h"
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>
#include <array>
#include <filesystem>
#include <vector>

namespace aegis
{
struct PlayerView;

// 1인칭 총 모델과 화면에 보이는 총구의 월드 위치를 관리한다.
class WeaponView
{
public:
    WeaponView() = default;
    WeaponView(const WeaponView&) = delete;
    WeaponView& operator=(const WeaponView&) = delete;
    bool Init(const std::filesystem::path& projectDirectory);
    void Reset();
    void OnShot(const glm::vec3& muzzle, const glm::vec3& direction);
    void Update(double realDeltaTime, double gameDeltaTime, float strafeAmount);
    void Draw(float aspect, bool showFlash, float raise) const;
    void DrawWorldEffects(const glm::mat4& projection, const glm::mat4& view, bool showFlash) const;
    glm::vec3 MuzzleWorld(const PlayerView& player) const;
    float Recoil() const { return recoil; }
    void DrawWorld(const glm::mat4& projection, const glm::mat4& view, const glm::vec3& position,
                   float rotYDegrees = 90) const;
    void Clear();

    int ShotCount() const
    {
        return shotCount;
    }

private:
    glm::mat4 ViewmodelTransform() const;
    void DrawMeshes(const glm::mat4& projection, const glm::mat4& mount, float glow) const;
    AtlasModel atlas;
    MuzzleEffect muzzleEffect;
    float recoil{};
    float tiltZ{};
    int shotCount{};
};

} // namespace aegis
