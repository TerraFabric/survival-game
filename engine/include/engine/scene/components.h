#pragma once
#include <glm/glm.hpp>

class Texture;

// Components are plain data. An entity is whatever components you give it.

struct Transform {
    glm::vec3 position{0}; // x is right, y is up, z is towards the camera
};

struct Sprite {
    const Texture* texture = nullptr; // owned by the scene
};
