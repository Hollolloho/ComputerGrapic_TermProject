#pragma once

#include "gameplay/combat/combat.h"
#include <glm/vec3.hpp>
#include <string>

namespace aegis::interlock_asset
{
const float entranceZ = -18.f;
const float exitZ = -31.f;
const glm::vec3 supply(-0.75f, 1.15f, -20.35f);
const glm::vec3 terminal(0.95f, 0.f, -20.35f);
const glm::vec3 exitSign(2.6f, 2.55f, -30.5f);

bool IsRemovedCover(const std::string& meshName);
glm::vec3 CoverOffset(const std::string& meshName);
void MoveCover(combat::Collider& collider);
}
