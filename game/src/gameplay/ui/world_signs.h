#pragma once
#include "korean_ui.h"

namespace aegis
{
class CampaignDoor;

class WorldSigns
{
public:
    bool Init(const std::filesystem::path& shaderDirectory = "shaders");
    void Draw(const glm::mat4& viewProjection, const glm::vec3& terminal, bool canAnalyze,
              const CampaignDoor* exit, float exitSignFrontOffset) const;
    void Clear();

private:
    mutable KoreanUi analysisSign;
    mutable KoreanUi exitSign;
};
} // namespace aegis
