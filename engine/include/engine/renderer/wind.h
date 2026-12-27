#pragma once
#include <glm/glm.hpp>

// Moves every corner whose Vertex has a sway. A scene without it is still.
struct Wind {
    float strength = 1;
    float time = 0; // in seconds. The game counts it up, so stopping the game stops the wind
};

// How fast the air moves at this place, in units per second. For what flies, such as particles.
glm::vec3 windSpeed(const Wind& wind, glm::vec3 place);
