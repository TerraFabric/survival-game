#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>

// What a player can ask the server for. Plain data, so it can go over a network.

// How he moves during a short time.
struct Command {
    glm::vec2 walk{0}; // x is right, y is towards the camera
    bool run = false;
    bool vault = false; // starts with a jump over what is in front of him
    float seconds = 0;
};

const int mostUnanswered = 60; // commands that a client sends without an answer. Then it waits

// Something that takes time, one at a time. The player stands still for it. None stops the current one.
// A client only fills in the first three, and the server puts it on the player as a component.
struct Task {
    enum Kind { None, Craft, Build, TakeApart, Read, Chop } kind = None;
    int recipe = 0;                   // its number, only for Craft
    entt::entity target = entt::null; // the blueprint, building, item or tree, for the others
    float time = 0, seconds = 0;      // how far it is, and how long it takes. For Chop, one hit
};

// What he can do with blueprints right away.
struct BuildAction {
    enum Kind { Place, Deliver, Cancel } kind;
    entt::entity target = entt::null; // only for the last two
    // Only for Place. The server rounds the position to the grid.
    int building = 0; // the number of its type
    glm::vec2 position{0};
    int turns = 0; // quarters
};

// Moves an item, once.
struct ItemAction {
    enum Kind { Put, Wear, Drop, Place, Read } kind;
    entt::entity item;
    entt::entity container = entt::null; // only for Put
    // Only for Place. The server finds the height of what is under the position.
    int count = 0; // of a stack, or 0 for all of it
    glm::vec3 position{0};
    float angle = 0;
};
