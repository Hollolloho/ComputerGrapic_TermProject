#pragma once
#include "gameplay/rendering/primitive_view.h"
#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include <vector>

namespace aegis
{
class MuzzleEffect : private PrimitiveView
{
public:
    bool Init(const std::filesystem::path& root);
    void Reset();
    void OnShot(const glm::vec3& muzzle, const glm::vec3& direction);
    void Update(float realDeltaTime, float gameDeltaTime);
    void DrawFlash(const glm::mat4& projection, const glm::vec3& center, const glm::vec3& forward) const;
    void DrawWorld(const glm::mat4& projection, const glm::mat4& view, bool showFlash) const;
    void Clear();

private:
    struct SmokeParticle
    {
        glm::vec3 position;
        glm::vec3 velocity;
        float angle;
        float age;
    };

    void DrawSmoke(const glm::mat4& projection, const glm::mat4& view) const;
    void BeginSprites(GLuint texture, GLenum blendDestination) const;
    void EndSprites() const;
    void DrawSprite(const glm::mat4& projection, const glm::vec3& center, const glm::vec2& size, float angle,
                    const glm::vec4& color) const;

    GLuint flashTexture{};
    GLuint smokeTexture{};
    float flashRemaining{};
    glm::vec3 flashOrigin{};
    glm::vec3 flashForward{};
    std::vector<SmokeParticle> smokeParticles;
};
} // namespace aegis
