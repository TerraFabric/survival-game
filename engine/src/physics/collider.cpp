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

void collide(entt::registry& registry) {
    auto all = registry.view<Transform, Collider>();
    for (auto [mover, transform, collider] : all.each()) {
        if (!collider.moves) continue;
        // More than once, because leaving one thing can push us into the next, as in a corner.
        for (int i = 0; i < 3; ++i)
            for (auto [other, otherTransform, otherCollider] : all.each())
                if (other != mover)
                    transform.position += pushOut(transform.position, collider.radius, otherTransform, otherCollider);
    }
}

bool isFree(entt::registry& registry, entt::entity entity, glm::vec3 position) {
    float radius = registry.get<Collider>(entity).radius;
    for (auto [other, transform, collider] : registry.view<Transform, Collider>().each())
        if (other != entity && pushOut(position, radius, transform, collider) != glm::vec3(0)) return false;
    return true;
}
