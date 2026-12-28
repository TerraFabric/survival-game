#pragma once
#include "commands.h"

void movePlayer(entt::registry& registry, entt::entity player, const Command& command);
void stopWalking(entt::registry& registry, entt::entity player);
void keepOnMap(entt::registry& registry, entt::entity player);

// These are also for zombies.
// Is the ground too far below his feet to step down?
bool isFalling(const entt::registry& registry, entt::entity player);
// After he moved: puts his feet on the ground, or lets him fall.
void findFooting(entt::registry& registry, entt::entity player, float seconds);

// The closest position on the map.
glm::vec3 clampToMap(glm::vec3 position);
