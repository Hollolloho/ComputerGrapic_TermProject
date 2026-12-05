#pragma once

#include "campaign_door.h"
#include "campaign_flow.h"
#include "gameplay/core/core_encounter.h"
#include "gameplay/turret/turret_encounter.h"
#include <array>
#include <vector>

namespace aegis
{
struct PatrolDronePlacement
{
    glm::vec3 position{0.f};
    float rotationYRadians{};
    float scale{1.f};
    float patrolEndZ{};
};

struct StageExitPlacement
{
    combat::ObjectId id{};
    float x{};
    float z{};
    float signFrontOffset{.055f}; // 문 충돌 상자의 앞면에서 안내판까지 거리
};

struct CampaignStageLayout
{
    glm::vec3 cameraStart{0.f};
    float cameraRotYDegrees{};
    float cameraRotXDegrees{};
    // 입구에서 전투 객체를 준비할 때 쓰는 시험 복도 시점.
    glm::vec3 entryCombatCameraStart{0.f};

    PatrolDronePlacement patrolDrone;
    std::vector<combat::ExtraDronePlacement> extraDrones;
    std::vector<combat::TurretPlacement> turrets;
    glm::vec3 midbossMount{0.f};
    float midbossScale{};

    // 권총 배치: 최소컷(빗나감 없이 구역을 끝내는 탄 수를 권총 한 자루 탄 수로 나눠 올림)보다 한 자루만 더 둔다.
    // 모든 구역은 꽉 찬 권총 한 자루(4발)를 들고 시작하고, 이 총도 구역 권총 수에 넣는다.
    // 나머지는 지정한 적이 지니고 있다가 쓰러질 때 떨어뜨린다.
    // 바닥 권총(pistols)은 드롭만으로 진행이 막힐 때 쓰는 예비 칸이며 지금은 비어 있다.
    std::vector<glm::vec3> pistols;
    std::vector<combat::PistolCarrier> pistolCarriers;
    int clearShots{}; // 빗나감 없이 구역을 끝내는 데 필요한 탄 수(검산용)
    StageExitPlacement exit;

    glm::vec3 coreCenter{0.f};
    float coreDroneScale{};
    std::array<glm::vec3, combat::CoreEncounter::DroneCount> coreDrones{};
    std::array<combat::TurretPlacement, combat::CoreEncounter::TurretCount> coreTurrets{};
};

const CampaignStageLayout& GetCampaignStageLayout(CampaignStage stage);
std::array<CampaignDoor, 4> CreateCampaignDoors();

} // namespace aegis
