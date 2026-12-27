#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <optional>
#include <vector>

// The way to a place, around everything that is solid: points to walk to, one after the other. It ends where the hands
// reach the place. Empty if he is already there, and nothing at all if there is no way.
// This is the A* algorithm on a grid. The server uses it to know if there is a way, and the client to walk.
std::optional<std::vector<glm::vec3>> findPath(entt::registry& registry, entt::entity walker, glm::vec3 place);
