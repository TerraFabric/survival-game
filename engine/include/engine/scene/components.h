#pragma once
#include "engine/renderer/camera.h" // Camera
#include "engine/renderer/sun.h"    // Sun
#include <glm/glm.hpp>

class Mesh;
class Texture;

// Components are plain data. An entity is whatever components you give it.

struct Transform {
    glm::vec3 position{0}; // x is right, y is up, z is towards the camera
    float angle = 0;       // turned around y, in radians: 0 faces the camera
};

struct Model {
    const Mesh* mesh = nullptr; // owned by the scene
};

struct Sprite {
    const Texture* texture = nullptr; // owned by the scene
};
