#pragma once
#include <glm/glm.hpp>

// Looks down at the world at an angle. In the world, x is right, y is up and z is towards us.
// There is no perspective: things far away are not smaller, so all pixels stay the same size.
// As a component, it looks at the position of its entity's Transform.
struct Camera {
    float pitch = glm::radians(30.0f); // 0 looks at the horizon, 90 degrees straight down
    float pixelsPerUnit = 18;          // a unit is about a meter, so a person is about 30 pixels tall
    float zoom = 0;                    // steps closer, or further away when negative. See Renderer::present
    int zoomTarget = 0;                // where zoom is going. It rests on whole steps, because those are the sharpest

    // Turns a world position into a screen position, for a picture of this many pixels.
    glm::mat4 matrix(glm::vec3 target, glm::ivec2 pictureSize) const;
    glm::vec3 snap(glm::vec3 position) const; // the nearest whole pixel of the picture, on the ground
};
