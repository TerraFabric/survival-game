#pragma once
#include "actions/player_action.h"

// What a swing does when it lands, see shared/combat.h.

// Hurts the closest zombie in front of him, and wears out the weapon.
Outcome landAttack(entt::registry& registry, entt::entity player);

// Does something stand between two people, such as a wall? They can reach and see over a fence.
bool isSomethingBetween(const entt::registry& registry, glm::vec3 feet, glm::vec3 otherFeet);
