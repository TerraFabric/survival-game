#pragma once
#include <entt/entt.hpp>

// A felled tree falls first, and then leaves its logs on the ground.
void letFall(entt::registry& registry, entt::entity tree); // only the falling. For one that did when the world was saved
void startFalling(entt::registry& registry, entt::entity tree); // also leaves a stump
bool moveFallingTrees(entt::registry& registry); // every tick. True if one of them reached the ground
