#include "enemy_power_on.h"
#include <algorithm>
#include <glm/geometric.hpp>
#include <numeric>

namespace aegis::combat
{
void EnemyPowerOn::Clear()
{
    startTimes.clear();
    elapsed = 0.f;
    dormant = false;
}

void EnemyPowerOn::Start(std::span<const glm::vec3> positions, const glm::vec3& eye)
{
    Clear();
    std::vector<std::size_t> order(positions.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    // 가까운 적부터 켜서 플레이어가 먼저 대응해야 할 적을 먼저 보여준다.
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b)
                     { return glm::distance(positions[a], eye) < glm::distance(positions[b], eye); });
    startTimes.resize(positions.size());
    for (std::size_t rank = 0; rank < order.size(); ++rank)
        startTimes[order[rank]] = PowerOnTuning.firstDelay + PowerOnTuning.stagger * static_cast<float>(rank);
}

void EnemyPowerOn::Update(float gameDeltaTime)
{
    if (!startTimes.empty())
        elapsed += gameDeltaTime;
}

float EnemyPowerOn::Progress(std::size_t slot) const
{
    if (dormant)
        return 0.f;
    if (slot >= startTimes.size())
        return 1.f;
    return std::clamp((elapsed - startTimes[slot]) / PowerOnTuning.rampSeconds, 0.f, 1.f);
}

float EnemyPowerOn::Light(std::size_t slot) const
{
    const float t = Progress(slot);
    if (t >= 1.f)
        return 1.f;
    const float eased = t * t * (3.f - 2.f * t);
    return PowerOnTuning.dormantLight + (1.f - PowerOnTuning.dormantLight) * eased;
}
} // namespace aegis::combat
