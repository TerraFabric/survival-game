#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <vector>

// Finds what is around a place without looking at everything in the world. It only knows what has a Transform and a Collider and stays where it is.
// To move such a thing, use registry.replace<Transform>, or it is still found at its old place.

void sortByPlace(entt::registry& registry); // once, while the registry is empty. Without it, thingsNear works too, but gives everything
// What could be this close to a place, seen from above. A few are further away.
std::vector<entt::entity> thingsNear(const entt::registry& registry, glm::vec3 position, float distance);
