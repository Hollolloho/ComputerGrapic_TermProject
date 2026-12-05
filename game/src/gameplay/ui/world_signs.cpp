// 분석 단말과 출구에 월드 좌표의 한글 안내판을 그린다.
#include "world_signs.h"
#include "gameplay/campaign/campaign_door.h"

namespace aegis
{
bool WorldSigns::Init(const std::filesystem::path& shaderDirectory)
{
    Clear();
    if (!analysisSign.Init(shaderDirectory) || !exitSign.Init(shaderDirectory))
    {
        Clear();
        return false;
    }
    return true;
}

void WorldSigns::Clear()
{
    analysisSign.Clear();
    exitSign.Clear();
}

void WorldSigns::Draw(const glm::mat4& viewProjection, const glm::vec3& terminal, bool canAnalyze,
                      const CampaignDoor* exit, float exitSignFrontOffset) const
{
    analysisSign.DrawWorld(L"드론 분석", canAnalyze ? L"단말을 보고 E" : L"적·적탄 정리 후", viewProjection,
                           terminal + glm::vec3(0, 1.52f, .30f), {.84f, .42f});
    if (!exit)
        return;

    const wchar_t* instruction = L"적·적탄 정리 후";
    if (exit->State() == DoorState::Closed)
        instruction = L"문을 보고 E";
    else if (exit->State() == DoorState::Opening)
        instruction = L"개방 중";
    else if (exit->State() == DoorState::Open)
        instruction = L"통과 가능";

    // 오른쪽 문틀 앞에 고정해 위로 올라가는 문짝과 겹치지 않게 둔다.
    const auto bounds = exit->Collider();
    const glm::vec3 position(bounds.maximum.x + .63f, 1.88f, bounds.maximum.z + exitSignFrontOffset);
    exitSign.DrawWorld(L"다음 구역", instruction, viewProjection, position, {.84f, .42f});
}
} // namespace aegis
