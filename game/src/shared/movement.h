#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>

// Systems: functions that go through every entity with certain components.
void movePlayers(entt::registry& registry, float seconds); // as their Controls say
void keepPlayersOnMap(entt::registry& registry);

// The closest position where all of a player can be seen.
glm::vec3 clampToMap(glm::vec3 position);
