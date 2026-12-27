#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <vector>

struct Transform;

// A component that stops others from walking through an entity. Seen from above, it is a box
// that turns with the entity, or a circle when the box has no size. It is as high as the sky, unless the entity also has Blocks.
struct Collider {
    glm::vec2 halfSize{0}; // of the box: from the middle to its sides, in x and z
    float radius = 0;      // of the circle. On a box, it makes it bigger and rounds the corners
    bool solid = true;     // off for what only takes up the ground, such as a blueprint. Everyone can walk through it
    bool moves = false;    // like a character, only for circles. These walk through each other
};

// Next to a Collider, for something with a height, holes or steps, such as a wall with a door in it. Then these boxes stop others,
// and the Collider only says what ground all of it takes up.
struct Block {
    glm::vec3 center, size; // in the space of the entity
};
struct Blocks {
    const std::vector<Block>* list; // owned by whoever knows the shape
};

// Whoever moves steps over what is lower than this, and fits below what is higher than that. In units above his feet.
const float stepHeight = 0.5f, bodyHeight = 1.7f;

// Pushes this entity out of everything it walked into that stays in place.
void collide(entt::registry& registry, entt::entity mover);

// Would this entity's circle touch nothing that stays in place, if it was at that position?
// From and to are the heights above the position that count.
bool isFree(entt::registry& registry, entt::entity entity, glm::vec3 position, float from = stepHeight, float to = bodyHeight);

// The same for only one other thing.
bool touches(const entt::registry& registry, glm::vec3 position, float radius, entt::entity other, float from = stepHeight, float to = bodyHeight);

// Do these two take up some of the same ground? The entities don't have to exist.
bool overlap(const Transform& a, const Collider& shapeA, const Transform& b, const Collider& shapeB);

// From a point on the ground to the closest side. 0 inside.
float distanceTo(glm::vec3 point, const Transform& transform, const Collider& shape);
