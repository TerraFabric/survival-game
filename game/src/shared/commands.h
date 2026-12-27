#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>

// What a player can ask the server for. Plain data, so it can go over a network later.

// What he is doing right now. The server remembers the last one it got.
struct Controls {
    glm::vec2 walk{0}; // x is right, y is towards the camera
    bool run = false;
    bool vault = false; // jump over what is in front of him, once
};

// Moves an item, once.
struct ItemAction {
    enum Kind { Put, Wear, Drop } kind;
    entt::entity item;
    entt::entity container = entt::null; // only for Put
};
