#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>

struct Transform;

// A component that stops others from walking through an entity. Seen from above, it is a box
// that turns with the entity, or a circle when the box has no size. Height doesn't matter.
struct Collider {
    glm::vec2 halfSize{0}; // of the box: from the middle to its sides, in x and z
    float radius = 0;      // of the circle. On a box, it makes it bigger and rounds the corners
    bool solid = true;     // off for what only takes up the ground, such as a blueprint. Everyone can walk through it
    bool moves = false;    // like a character, only for circles. These walk through each other
};

// Pushes this entity out of everything it walked into that stays in place.
void collide(entt::registry& registry, entt::entity mover);

// Would this entity's circle touch nothing that stays in place, if it was at that position?
bool isFree(entt::registry& registry, entt::entity entity, glm::vec3 position);

// Do these two take up some of the same ground? The entities don't have to exist.
bool overlap(const Transform& a, const Collider& shapeA, const Transform& b, const Collider& shapeB);

// From a point on the ground to the closest side. 0 inside.
float distanceTo(glm::vec3 point, const Transform& transform, const Collider& shape);
