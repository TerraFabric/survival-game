#pragma once
#include "engine/renderer/camera.h" // Camera
#include "engine/renderer/fog.h"    // Fog
#include "engine/renderer/sight.h"  // Sight
#include "engine/renderer/sun.h"    // Sun
#include "engine/renderer/wind.h"   // Wind
#include <glm/glm.hpp>

class Mesh;
class Texture;

// Components are plain data. An entity is whatever components you give it. For one with its own logic, see behavior.h.

struct Transform {
    glm::vec3 position{0}; // x is right, y is up, z is towards the camera
    glm::vec3 angles{0};   // turned around x, y and z, in radians. All 0 faces the camera
};

struct Model {
    const Mesh* mesh = nullptr; // owned by the scene
    bool edgeLines = true;      // off for leaves, or every leaf gets an outline
    bool castsShadow = true;
    bool hidesCharacters = true; // off for grass, or the feet in it would show as a silhouette
    float visibleTo = 1000;      // cut off above this height in the world, such as a wall in front of someone. It still casts its whole shadow
    bool facesCamera = false;    // for flat things such as blades of grass: each turns to the camera, around its windPoint
    const Mesh* glass = nullptr; // a part of it that we can see through. It has no shadow
};

// Instead of a Model, for something that isn't really there yet. See Renderer::drawPreview.
struct Preview {
    const Mesh* mesh = nullptr; // owned by the scene
    glm::vec4 color{1};         // the last number is how solid it looks
};

struct Sprite {
    const Texture* texture = nullptr; // owned by the scene
};
