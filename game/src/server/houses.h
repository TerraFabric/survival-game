#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>

// The houses that stand in a new world, from assets/data/houses.json. They are made of the same buildings that players can build.
void addHouses(entt::registry& registry);
bool isCloseToHouse(const entt::registry& registry, glm::vec3 position, float distance); // for what grows
