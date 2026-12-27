#pragma once
#include "building.h"
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <string>

// Buildings with several floors: what someone stands on, and what holds up what.

const float storeyHeight = 2.8f; // units, from one floor to the next. Walls and stairs in buildings.json are this high
const int mostStoreys = 4;

int storeyAt(float height); // 0 is on the ground. Someone who is almost at the top of the stairs counts as up there

// What is below someone's feet: the highest floor or step of stairs that he can still step on.
struct Ground {
    float height = 0;
    entt::entity on = entt::null; // the floor or stairs, or null for the earth
};
Ground groundUnder(const entt::registry& registry, glm::vec3 position);
// How high the top of this floor or these stairs is at that place, seen from above. Nothing if it is not there.
std::optional<float> topAt(const Transform& transform, const BuildingType& type, glm::vec3 position);

// Why it would fall down there, or an empty text if something holds it up. Without: a building that doesn't count.
std::string supportProblem(const entt::registry& registry, BuildingId id, const Transform& place, entt::entity without = entt::null);
bool holdsSomethingUp(const entt::registry& registry, entt::entity building);
