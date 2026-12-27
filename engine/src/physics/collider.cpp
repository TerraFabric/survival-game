#include "engine/physics/collider.h"
#include "engine/scene/components.h"

// Turns a direction on the ground, the same way as Transform::angles.y does.
static glm::vec2 turn(glm::vec2 v, float angle) {
    float c = glm::cos(angle), s = glm::sin(angle);
    return {c * v.x + s * v.y, c * v.y - s * v.x};
}

// How far a circle has to move to get out of a box around 0. No movement if they don't touch.
static glm::vec2 pushOut(glm::vec2 center, float reach, glm::vec2 halfSize) {
    glm::vec2 closest = glm::clamp(center, -halfSize, halfSize); // the point of the box closest to the circle
    glm::vec2 away = center - closest;
    float distance = glm::length(away);
    if (distance >= reach) return {0, 0};
    if (distance > 0) return away / distance * (reach - distance);

    // The middle of the circle is inside the box: leave through the closest side.
    glm::vec2 depth = halfSize - glm::abs(center);
    if (depth.x < depth.y) return {(depth.x + reach) * (center.x < 0 ? -1 : 1), 0};
    return {0, (depth.y + reach) * (center.y < 0 ? -1 : 1)};
}

// The same for a circle at a position in the world, and another entity's collider.
static glm::vec3 pushOut(glm::vec3 position, float radius, const Transform& other, const Collider& collider) {
    // Look at it from the box's side, as if the box was at 0 and not turned.
    glm::vec2 offset(position.x - other.position.x, position.z - other.position.z);
    glm::vec2 push = pushOut(turn(offset, -other.angles.y), radius + collider.radius, collider.halfSize);
    push = turn(push, other.angles.y);
    return {push.x, 0, push.y};
}

void collide(entt::registry& registry, entt::entity mover) {
    glm::vec3& position = registry.get<Transform>(mover).position;
    float radius = registry.get<Collider>(mover).radius;
    // More than once, because leaving one thing can push us into the next, as in a corner.
    for (int i = 0; i < 3; ++i)
        for (auto [other, transform, collider] : registry.view<Transform, Collider>().each())
            if (other != mover && collider.solid && !collider.moves) position += pushOut(position, radius, transform, collider);
}

bool isFree(entt::registry& registry, entt::entity entity, glm::vec3 position) {
    float radius = registry.get<Collider>(entity).radius;
    for (auto [other, transform, collider] : registry.view<Transform, Collider>().each())
        if (other != entity && collider.solid && !collider.moves && pushOut(position, radius, transform, collider) != glm::vec3(0)) return false;
    return true;
}

// How far a turned box reaches from its middle in a direction.
static float reachAlong(glm::vec2 direction, float angle, const Collider& shape) {
    glm::vec2 own = glm::abs(turn(direction, -angle));
    return own.x * shape.halfSize.x + own.y * shape.halfSize.y + shape.radius;
}

bool overlap(const Transform& a, const Collider& shapeA, const Transform& b, const Collider& shapeB) {
    if (shapeA.halfSize == glm::vec2(0)) return pushOut(a.position, shapeA.radius, b, shapeB) != glm::vec3(0);
    if (shapeB.halfSize == glm::vec2(0)) return pushOut(b.position, shapeB.radius, a, shapeA) != glm::vec3(0);

    // Two boxes. If we can look along one of their sides and see a gap between them, they don't touch.
    glm::vec2 offset(b.position.x - a.position.x, b.position.z - a.position.z);
    for (float angle : {a.angles.y, b.angles.y})
        for (glm::vec2 side : {glm::vec2(1, 0), glm::vec2(0, 1)}) {
            glm::vec2 direction = turn(side, angle);
            float distance = glm::abs(glm::dot(offset, direction));
            if (distance >= reachAlong(direction, a.angles.y, shapeA) + reachAlong(direction, b.angles.y, shapeB)) return false;
        }
    return true;
}

float distanceTo(glm::vec3 point, const Transform& transform, const Collider& shape) {
    glm::vec2 offset = turn({point.x - transform.position.x, point.z - transform.position.z}, -transform.angles.y);
    glm::vec2 outside = glm::max(glm::abs(offset) - shape.halfSize, glm::vec2(0));
    return glm::max(glm::length(outside) - shape.radius, 0.0f);
}
