#pragma once
#include "shared/building.h"
#include <entt/entt.hpp>
#include <glm/glm.hpp>

class Input;

// Everything that is under the mouse lies on one line, which goes from the ground to the camera.
struct MouseRay {
    glm::vec3 ground{0}, toCamera{0, 1, 0};
    float pixel = 0; // the size of one, in units

    glm::vec3 at(float distance) const { return ground + distance * toCamera; }
    bool isNear(glm::vec3 position) const; // can the line go through something that stands here? Quick, to skip nearly everything
};
MouseRay mouseRay(const entt::registry& registry, const Input& input);

// How far along the line it leaves a box: the further, the closer to the camera. -infinity if it misses the box.
// Low and high are its corners, before it was moved and turned.
float hitBox(const MouseRay& ray, const Transform& transform, glm::vec3 low, glm::vec3 high);

// The same for all boxes of a building, up to the height where it is cut off. See Model::visibleTo.
struct BuildingHit {
    float distance;
    bool onTop; // of one of its boxes, and not at a side
};
BuildingHit hitBuilding(const MouseRay& ray, const Transform& transform, const BuildingType& type, float visibleTo = 1000);

// Where the line first meets a building or the ground, to put an item there.
struct PointedSurface {
    glm::vec3 position;
    bool onTop; // or it is the side of something, and nothing can stand there
};
PointedSurface surfaceAt(const entt::registry& registry, const MouseRay& ray);
