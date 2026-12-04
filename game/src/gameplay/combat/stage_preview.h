// 구역을 끝내고 출구 문이 열리면 다음 구역의 적을 꺼진 채로 미리 보여준다.
// 그리기만 한다(AI·충돌·탄·경고 없음). 문을 넘으면 실제 구역이 같은 자리·자세로 불러와진다.
#pragma once

#include "gameplay/campaign/campaign_flow.h"
#include "gameplay/core/core_encounter.h"
#include "gameplay/turret/turret_encounter.h"

namespace aegis
{
struct CampaignStageLayout;

// 구역 배치표대로 드론·포탑·중간 보스를 둔다. 실제 구역과 미리보기가 같은 함수를 써서 자리가 어긋나지 않는다.
void PlaceStageEnemies(combat::TurretEncounter& encounter, const CampaignStageLayout& layout);

class StagePreview
{
public:
    // 다음 구역의 적을 배치하고 모두 꺼진 상태로 둔다.
    void Build(CampaignStage next);
    void Clear() { active = false; }
    bool Active() const { return active; }
    bool IsCore() const { return stage == CampaignStage::Boss; }
    const combat::TurretEncounter& Encounter() const { return encounter; }
    const combat::CoreEncounter& Core() const { return core; }

private:
    combat::TurretEncounter encounter;
    combat::CoreEncounter core;
    CampaignStage stage{CampaignStage::Entry};
    bool active{};
};
} // namespace aegis
