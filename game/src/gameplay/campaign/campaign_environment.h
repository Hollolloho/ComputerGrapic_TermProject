#pragma once

#include "campaign_door.h"
#include "campaign_flow.h"
#include "hangar_view.h"
#include "combat_map/CombatMap.h"
#include "combat_map/corridor_layout.generated.h"
#include "gameplay/rendering/mesh_renderer.h"
#include <array>

namespace aegis
{
// 입구, 복도와 전투 맵의 표시 자원을 관리한다.
class CampaignEnvironment
{
public:
    bool Init(const std::filesystem::path& root);
    void Update(float seconds) { hangar.Update(seconds); }
    void DrawEntry(int width, int height, const glm::mat4& viewProjection,
                   const glm::vec3& eye, const CampaignDoor& door) const;
    void DrawBattle(const glm::mat4& viewProjection, const glm::vec3& eye,
                    CampaignStage stage, float entryDoorProgress, const std::array<CampaignDoor, 4>& doors) const;
    void Clear();

private:
    struct CorridorObject
    {
        glm::mat4 model{1.0f};
        std::vector<DrawMesh> meshes;
    };

    bool InitCorridor(const std::filesystem::path& root);
    bool InitEntry(const std::filesystem::path& root);
    void DrawHangar(const glm::mat4& viewProjection, const glm::vec3& eye, const CampaignDoor& door) const;
    void DrawEntryDoor(const glm::mat4& viewProjection, const glm::vec3& eye,
                       const CampaignDoor& door) const;
    void DrawDoor(const glm::mat4& viewProjection, const CampaignDoor& door) const;

    std::vector<DrawMesh> entryRoom, entryTerminal;
    std::array<CorridorObject, corridor_asset::placements.size()> corridor;
    CombatMap combatMap;
    MeshRenderer renderer;
    HangarView hangar;
};
} // namespace aegis
