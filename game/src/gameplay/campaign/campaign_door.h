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
    Open
};

class CampaignDoor
{
public:
    CampaignDoor(combat::ObjectId id, float x, float z);

    void Reset();
    bool Unlock();
    bool Open();
    void Update(float realDeltaTime);
    bool Passed(const glm::vec3& eye) const;
    bool IsInFront(const glm::vec3& eye) const;
    DoorState State() const { return state; }
    combat::Collider Collider() const;
    glm::mat4 PanelModel(int side) const;

private:
    combat::Collider closedBounds;
    DoorState state{DoorState::Locked};
    float progress{};
};
} // namespace aegis
