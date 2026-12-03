#pragma once

#include "gameplay/combat/combat.h"
#include <glm/mat4x4.hpp>

namespace aegis
{
enum class DoorState
{
    Locked,
    Closed,
    Opening,
    Open,
    Closing
};

class CampaignDoor
{
public:
    CampaignDoor(combat::ObjectId id, float x, float z);

    void Reset();
    bool Unlock();
    bool Open();
    void Close();
    // 이미 지나온 문처럼 바로 완전히 열린 상태로 둔다(스테이지 바로가기용).
    void SetOpen();
    // 이번 갱신에서 완전히 열렸으면 true를 반환한다.
    bool Update(float realDeltaTime);
    bool Passed(const glm::vec3& eye) const;
    bool IsInFront(const glm::vec3& eye) const;
    DoorState State() const { return state; }
    float Progress() const { return progress; }
    combat::Collider Collider() const;
    glm::mat4 PanelModel(int side) const;

private:
    combat::Collider closedBounds;
    DoorState state{DoorState::Locked};
    float progress{};
};
} // namespace aegis
