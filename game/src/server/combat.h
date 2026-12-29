#pragma once
#include "actions/player_action.h"
#include "shared/components.h"

// What a swing does when it lands, see shared/combat.h.

// Hurts the closest zombie in front of him, and wears out the weapon. Without a zombie, it can break a window.
Outcome landAttack(entt::registry& registry, entt::entity player);
void breakGlass(entt::registry& registry, entt::entity player, entt::entity window, bool withBody); // his body or bare hands can get cut
bool jumpThroughGlass(entt::registry& registry, entt::entity player, const Vault& jump); // when he starts to jump. True if it broke

// Does something stand between two people, such as a wall? They can reach and see over a fence, and see through glass.
bool isSomethingBetween(const entt::registry& registry, glm::vec3 feet, glm::vec3 otherFeet, bool seesThroughGlass = false);
