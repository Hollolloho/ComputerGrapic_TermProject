#include "campaign_door.h"
#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>

namespace aegis
{
namespace
{
// 전투 맵 OBJ의 문틀은 모두 동일한 너비와 높이를 사용한다.
const float HalfWidth = 1.46f;
const float DoorHeight = 3.19f;
const float HalfDepth = 0.12f;
const float OpeningSeconds = 1.0f;
}

CampaignDoor::CampaignDoor(combat::ObjectId id, float x, float z)
    : closedBounds{id, combat::HitKind::Wall, {x - HalfWidth, 0, z - HalfDepth},
                   {x + HalfWidth, DoorHeight, z + HalfDepth}}
{
}

void CampaignDoor::Reset()
{
    state = DoorState::Locked;
    progress = 0;
}

bool CampaignDoor::Unlock()
{
    if (state != DoorState::Locked)
        return false;
    state = DoorState::Closed;
    return true;
}

bool CampaignDoor::Open()
{
    if (state != DoorState::Closed)
        return false;
    state = DoorState::Opening;
    return true;
}

void CampaignDoor::SetOpen()
{
    state = DoorState::Open;
    progress = 1.f;
}

void CampaignDoor::Close()
{
    if (state == DoorState::Open)
        state = DoorState::Closing;
}

bool CampaignDoor::Update(float realDeltaTime)
{
    if (state == DoorState::Closing)
    {
        progress = std::max(0.f, progress - realDeltaTime / OpeningSeconds);
        if (progress == 0.f)
            Reset();
        return false;
    }
    if (state != DoorState::Opening)
        return false;
    progress = std::min(1.f, progress + realDeltaTime / OpeningSeconds);
    if (progress < 1.f)
        return false;
    state = DoorState::Open;
    return true;
}

bool CampaignDoor::IsInFront(const glm::vec3& eye) const
{
    return eye.z >= closedBounds.maximum.z && eye.z <= closedBounds.maximum.z + 2.f &&
           eye.x >= closedBounds.minimum.x - .4f && eye.x <= closedBounds.maximum.x + .4f;
}

bool CampaignDoor::Passed(const glm::vec3& eye) const
{
    return state == DoorState::Open && eye.z < closedBounds.minimum.z - .05f &&
           eye.x > closedBounds.minimum.x && eye.x < closedBounds.maximum.x;
}

combat::Collider CampaignDoor::Collider() const
{
    // 완전히 열릴 때까지 이동과 탄환을 막는다.
    auto box = closedBounds;
    box.enabled = state != DoorState::Open;
    return box;
}

glm::mat4 CampaignDoor::PanelModel(int side) const
{
    const auto center = (closedBounds.minimum + closedBounds.maximum) * .5f;
    const float eased = progress * progress * (3.f - 2.f * progress);
    // 기존 복도의 좌우 문짝을 문틀에 맞춘 뒤 위로 밀어 넣는다.
    const glm::vec3 position(center.x + side * HalfWidth * .5f, DoorHeight * eased,
                             center.z - .056f);
    const glm::vec3 size(HalfWidth / 1.4f, DoorHeight / 2.91f, .8f);
    return glm::scale(glm::translate(glm::mat4(1), position), size);
}
} // namespace aegis
