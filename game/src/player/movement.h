#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>

class Input;

// Systems: functions that go through every entity with certain components.
void movePlayer(entt::registry& registry, const Input& input, float seconds); // walks, or runs with Shift
void keepPlayerOnMap(entt::registry& registry, float mapSize);

// The closest position where all of the player can be seen.
glm::vec3 clampToMap(glm::vec3 position, float mapSize);
