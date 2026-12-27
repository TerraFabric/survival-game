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

// To make something, he sends the number of the recipe, or this.
const int stopCrafting = -1;

// Moves an item, once.
struct ItemAction {
    enum Kind { Put, Wear, Drop } kind;
    entt::entity item;
    entt::entity container = entt::null; // only for Put
};
