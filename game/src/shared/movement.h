#pragma once
#include "commands.h"

void movePlayer(entt::registry& registry, entt::entity player, const Command& command);
void keepOnMap(entt::registry& registry, entt::entity player);

// The closest position where all of a player can be seen.
glm::vec3 clampToMap(glm::vec3 position);
