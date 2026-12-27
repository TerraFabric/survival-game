#pragma once
#include <glm/glm.hpp>

// Looks down at the world at an angle. In the world, x is right, y is up and z is towards us.
// There is no perspective: things far away are not smaller, so all pixels stay the same size.
// As a component, it looks at the position of its entity's Transform, or as close to it as the map allows.
struct Camera {
    float pitch = glm::radians(30.0f); // 0 looks at the horizon, 90 degrees straight down
    float pixelsPerUnit = 18;          // a unit is about a meter, so a person is about 30 pixels tall
    float zoom = 0;                    // steps closer, or further away when negative. See Renderer::present
    int zoomTarget = 0;                // where zoom is going. It rests on whole steps, because those are the sharpest
    glm::vec2 mapSize{0};              // in units, around the middle of the world. The view stays inside. 0 is no map

    // How many window pixels one picture pixel has to cover, at least, or we would see more than the whole map.
    int smallestScale(glm::vec2 windowSize) const;
    // How many window pixels one picture pixel covers. A whole number when the zoom rests,
    // so every pixel is a square of the same size, and something in between while it moves.
    float scale(glm::ivec2 windowSize) const;
    // The point on the ground that is drawn at this pixel of the window.
    glm::vec3 groundAt(glm::vec2 windowPixel, glm::ivec2 windowSize, glm::vec3 target) const;
    // The other way around: the pixel of the window where this point of the world is drawn.
    glm::vec2 windowAt(glm::vec3 position, glm::ivec2 windowSize, glm::vec3 target) const;
    glm::vec3 back() const; // the direction from the world towards the camera
    // The point closest to target where the view shows nothing outside the map. The view is that many pixels.
    glm::vec3 keepOnMap(glm::vec3 target, glm::vec2 viewSize) const;
    // Turns a world position into a screen position, for a picture of this many pixels.
    glm::mat4 matrix(glm::vec3 target, glm::ivec2 pictureSize) const;
    glm::vec3 snap(glm::vec3 position) const; // the nearest whole pixel of the picture, on the ground
};
