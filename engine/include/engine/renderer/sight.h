#pragma once
#include <glm/glm.hpp>

// What someone can see. Everything outside of it is covered with fog. As a component, it starts at the position
// of its entity's Transform. A scene without it shows everything.
struct Sight {
    float angle = 0;                       // where he looks: around y, as in Transform::angles
    float width = glm::radians(130.0f);    // of the whole view, from its left to its right side
    float near = 1.8f;                     // units around him that are always clear, because he notices what is so close
    glm::vec3 color{0.13f, 0.18f, 0.26f};
    float strength = 0.65f;                // how much the fog hides: 0 nothing, 1 everything
};
