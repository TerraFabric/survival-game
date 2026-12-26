#pragma once
#include <glm/glm.hpp>

// Makes things fade into a color with distance. Distances are in units, measured
// from the point the camera looks at, so what is around the player stays clear.
struct Fog {
    glm::vec3 color{0.24f, 0.40f, 0.60f};
    float start = 1.5f;     // no fog before this
    float end = 8;          // full fog from here on
    float strength = 0.85f; // how much full fog hides: 0 nothing, 1 everything
};
