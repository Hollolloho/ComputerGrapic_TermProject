#pragma once

#include "campaign_door.h"
#include "gameplay/rendering/mesh_renderer.h"

namespace aegis
{
// 원자로 격리 통로와 방폭문의 외장을 그린다.
class HangarView
{
public:
    bool Init(const std::filesystem::path& root);
    void Update(float seconds);
    GLuint SurfaceTexture() const { return surfaceTexture; }
    void Draw(const glm::mat4& scene, const glm::vec3& eye, const CampaignDoor& door) const;
    void Clear();

private:
    struct RoomMesh
    {
        DrawMesh mesh;
        glm::vec3 emission{};
        int material{};
    };

    bool LoadRoom(const std::filesystem::path& file);
    void DrawDoorFace(const glm::mat4& scene, const CampaignDoor& door) const;
    void DrawVapor(const glm::mat4& scene) const;

    std::vector<RoomMesh> room;
    GLuint program{}, doorTexture{}, surfaceTexture{}, concreteTexture{}, vaporAtlas{}, quadVao{};
    GLint transform{}, model{}, mode{}, tint{}, emission{}, material{}, eyePosition{}, gateOpen{}, timeLocation{};
    float time{};
};
} // namespace aegis
