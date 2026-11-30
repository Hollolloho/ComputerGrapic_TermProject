#pragma once

#include "campaign_door.h"
#include "gameplay/rendering/mesh_renderer.h"

namespace aegis
{
// 격납고 셸, 정비등과 입구 방폭문의 외장을 그린다.
class HangarView
{
public:
    bool Init(const std::filesystem::path& root);
    void Draw(const std::vector<DrawMesh>& room, const glm::mat4& scene,
              const glm::vec3& eye, const CampaignDoor& door) const;
    void Clear();

private:
    void DrawDoorFace(const glm::mat4& scene, const CampaignDoor& door) const;

    GLuint program{}, doorTexture{}, quadVao{};
    GLint transform{}, model{}, mode{}, tint{}, eyePosition{}, gateOpen{};
};
} // namespace aegis
