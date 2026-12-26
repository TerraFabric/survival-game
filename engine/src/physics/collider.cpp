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

void collide(entt::registry& registry) {
    auto all = registry.view<Transform, Collider>();
    for (auto [mover, transform, collider] : all.each()) {
        if (!collider.moves) continue;
        // More than once, because leaving one thing can push us into the next, as in a corner.
        for (int i = 0; i < 3; ++i)
            for (auto [other, otherTransform, otherCollider] : all.each()) {
                if (other == mover) continue;
                // Look at it from the box's side, as if the box was at 0 and not turned.
                glm::vec2 offset(transform.position.x - otherTransform.position.x, transform.position.z - otherTransform.position.z);
                float angle = otherTransform.angles.y;
                glm::vec2 push = pushOut(turn(offset, -angle), collider.radius + otherCollider.radius, otherCollider.halfSize);
                push = turn(push, angle);
                transform.position += glm::vec3(push.x, 0, push.y);
            }
    }
}
