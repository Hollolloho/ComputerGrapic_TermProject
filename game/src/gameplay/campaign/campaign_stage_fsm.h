// 캠페인 스테이지 유한 상태 기계(FSM)의 상태표와 F키 바로가기 설정.
// 상태는 스테이지 하나이고, 전이는 두 가지다.
//   1. 진행: 출구를 통과하면 상태표의 next로 넘어간다.
//   2. 바로가기: F키를 누르면 정해진 스테이지로 바로 들어간다(개발·시연용).
#pragma once

#include "campaign_flow.h"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <array>

namespace aegis
{
struct CampaignStageState
{
    CampaignStage stage;
    CampaignStage next;
    bool hasNext; // 마지막 스테이지(보스)는 다음 상태가 없다.
    const char* name; // 창 제목·로그에 쓰는 이름
};

// 캠페인 순서대로 적는다. 진행 전이는 이 표만 보고 결정한다.
inline constexpr std::array<CampaignStageState, 5> CampaignStageTable{{
    {CampaignStage::Entry, CampaignStage::Corridor, true, "ENTRY"},
    {CampaignStage::Corridor, CampaignStage::Interlock, true, "CORRIDOR"},
    {CampaignStage::Interlock, CampaignStage::Maintenance, true, "INTERLOCK"},
    {CampaignStage::Maintenance, CampaignStage::Boss, true, "MAINTENANCE"},
    {CampaignStage::Boss, CampaignStage::Boss, false, "BOSS"},
}};

struct StageShortcut
{
    int key; // GLFW 키 코드
    CampaignStage stage;
};

// F1~F4: 입구 연출(Entry) 다음의 전투 스테이지 네 곳을 캠페인 순서대로 연결한다.
inline constexpr std::array<StageShortcut, 4> StageShortcuts{{
    {GLFW_KEY_F1, CampaignStage::Corridor},
    {GLFW_KEY_F2, CampaignStage::Interlock},
    {GLFW_KEY_F3, CampaignStage::Maintenance},
    {GLFW_KEY_F4, CampaignStage::Boss},
}};

inline const CampaignStageState& FindStageState(CampaignStage stage)
{
    for (const auto& state : CampaignStageTable)
    {
        if (state.stage == stage)
            return state;
    }
    return CampaignStageTable.front();
}

// 키에 연결된 스테이지가 있으면 stage에 넣고 true를 돌려준다.
inline bool FindStageShortcut(int key, CampaignStage& stage)
{
    for (const auto& shortcut : StageShortcuts)
    {
        if (shortcut.key == key)
        {
            stage = shortcut.stage;
            return true;
        }
    }
    return false;
}
} // namespace aegis
