#pragma once

#include <glm/glm.hpp>

namespace aegis
{

class PlayerCamera
{
public:
    PlayerCamera();
    void Reset();
    void SetPose(const glm::vec3& position, float rotYDegrees, float rotXDegrees);
    void MoveRoot(const glm::vec3& displacement);
    void Rotate(float deltaRotX, float deltaRotY);
    glm::mat4 ParentTransform() const;
    glm::vec3 EyePosition() const;
    glm::vec3 ViewDirection() const;
    glm::mat4 ViewMatrix() const;

private:
    glm::vec3 rootPosition{};
    float rotY{};
    float rotX{};
};

} // namespace aegis
