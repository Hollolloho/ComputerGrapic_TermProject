#include "interlock_layout.h"

namespace aegis::interlock_asset
{
namespace
{
struct CoverMove
{
    const char* name;
    const char* prefix;
    combat::ObjectId firstCollider, lastCollider;
    glm::vec3 offset;
};

// 본체뿐 아니라 같은 엄폐물의 테두리, 슬랫, 상태등도 함께 옮긴다.
const CoverMove covers[] = {
    // 중앙 사선을 열고 입구 왼쪽에 권총을 회수할 엄폐를 둔다.
    {"Cover_B01", "B01_", 40642, 40660, {-2.65f, 0, 1.9f}},
    {"Cover_B02", "B02_", 40661, 40679, {-1.95f, 0, 4.1f}},
    {"Cover_B03", "B03_", 40680, 40698, {.27f, 0, 6.65f}},
    {"Cover_D01", "D01_", 40737, 40755, {1.88f, 0, -.9f}},
    {"Cover_D02", "D02_", 40756, 40774, {.58f, 0, 3.1f}}};
}

glm::vec3 CoverOffset(const std::string& meshName)
{
    for (const auto& move : covers)
        if (meshName == move.name || meshName.find(move.prefix) == 0)
            return move.offset;
    return {};
}

void MoveCover(combat::Collider& collider)
{
    for (const auto& move : covers)
    {
        if (collider.id < move.firstCollider || collider.id > move.lastCollider)
            continue;
        collider.minimum += move.offset;
        collider.maximum += move.offset;
        return;
    }
}
}
