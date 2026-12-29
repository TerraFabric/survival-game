#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <optional>
#include <vector>

// The way to a place, around everything that is solid: points to walk to, one after the other. It ends where the hands
// reach the place. Empty if he is already there, and nothing at all if there is no way.
// It goes up and down stairs, and through closed doors: who walks there opens them.
// Climbs: a zombie. It also goes through windows, and through what it first has to break if the way around is much longer.
// This is the A* algorithm on a grid. The server uses it to know if there is a way, and the client to walk.
std::optional<std::vector<glm::vec3>> findPath(entt::registry& registry, entt::entity walker, glm::vec3 place, bool climbs = false);
// The same to the closest side of a thing. He stops next to a blueprint, not in it, or he would be in the way.
std::optional<std::vector<glm::vec3>> findPathTo(entt::registry& registry, entt::entity walker, entt::entity thing);
