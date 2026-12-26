#pragma once
#include <glm/glm.hpp>

// Looks down at the world at an angle. In the world, x is right, y is up and z is towards us.
// There is no perspective: things far away are not smaller, so all pixels stay the same size.
struct Camera {
    static constexpr float pitch = glm::radians(30.0f); // 0 looks at the horizon, 90 straight down
    static constexpr float pixelsPerUnit = 18;          // a unit is about a meter, so a person is about 30 pixels tall

    glm::vec3 target{0}; // the point in the middle of the screen

    glm::mat4 matrix() const; // turns a world position into a screen position

    // Moves a point on the ground to the nearest whole pixel of the picture.
    static glm::vec3 snap(glm::vec3 position);
};
