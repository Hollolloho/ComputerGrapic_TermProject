#pragma once

#include "gameplay/combat/combat.h"
#include <array>
#include <glm/vec3.hpp>
#include <string>

namespace aegis::interlock_asset
{
const float entranceZ = -18.f;
const float exitZ = -31.f;
const glm::vec3 playerStart(0.f, 0.f, -19.2f);
const glm::vec3 supply(-0.75f, 1.15f, -20.35f);
const glm::vec3 terminal(0.95f, 0.f, -20.35f);
const glm::vec3 exitSign(2.6f, 2.55f, -30.5f);
const glm::vec3 bossMount(0.f, 4.7f, -27.7f);
const float bossScale = .65f;
const float droneScale = .6f;
const float dronePatrolOffset = -1.f;
const std::array<glm::vec3, 4> drones{{
    {-3.3f, 2.6f, -24.f}, {1.2f, 2.6f, -25.8f}, {4.2f, 2.6f, -25.f}, {-1.5f, 2.6f, -22.5f}}};
const std::array<glm::vec3, 4> pistols{{
    {-2.55f, .12f, -18.72f}, // 입구 왼쪽 엄폐
    {-4.3f, .12f, -20.65f}, {-3.45f, .12f, -20.6f}, // 왼쪽 측면 엄폐
    {4.2f, .12f, -20.4f}}}; // 오른쪽 측면 엄폐

glm::vec3 CoverOffset(const std::string& meshName);
void MoveCover(combat::Collider& collider);
}
