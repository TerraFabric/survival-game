#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <string>

// Putting an item at an exact place in the world: on the ground, or on top of a part of a building,
// such as a table or the board of a shelf. It stays a normal item, so anyone in reach can take it.

// The height of the highest thing to stand on at this place that is not above it. 0 is the ground.
float surfaceUnder(const entt::registry& registry, glm::vec3 position);

// Why an item can't stand here, or an empty text if it can. Doesn't ask how far away it is.
std::string placeItemProblem(const entt::registry& registry, glm::vec3 position);

// So many of a stack, or all of it with 0. Doesn't ask if it is possible.
void placeItem(entt::registry& registry, entt::entity item, int count, glm::vec3 position, float angle);

void letItemsFall(entt::registry& registry); // after what they stood on is gone
