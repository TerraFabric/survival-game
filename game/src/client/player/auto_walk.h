#pragma once
#include <deque>
#include <entt/entt.hpp>
#include <glm/glm.hpp>

// Walks our player to where his Task has to happen. It presses the keys for him, so to the rest it is normal walking.
class AutoWalk {
public:
    // Which way to walk now, as in Command. 0 if the Task doesn't need it, or when he is there.
    glm::vec2 update(entt::registry& registry, entt::entity player, bool run, float seconds);

private:
    std::deque<glm::vec3> path;
    float age = 0; // seconds since we looked for this path
    bool walking = false;
};
