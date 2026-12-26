#pragma once
#include <glm/glm.hpp>

// The light of the whole scene.
struct Sun {
    glm::vec3 direction{0.6f, 1.0f, 0.35f}; // from the ground towards the sun
    glm::vec3 light{1.10f, 1.07f, 1.00f};   // color where it shines
    glm::vec3 shade{0.50f, 0.55f, 0.68f};   // color where it doesn't, a little blue
};
