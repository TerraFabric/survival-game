#include "engine/physics/collider.h"
#include "engine/physics/near.h"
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
    glm::vec2 offset(position.x - other.position.x, position.z - other.position.z);
    const float reach = radius + collider.radius, most = reach + collider.halfSize.x + collider.halfSize.y;
    if (glm::dot(offset, offset) > most * most) return glm::vec3(0); // most things are far away
    // Look at it from the box's side, as if the box was at 0 and not turned.
    glm::vec2 push = pushOut(turn(offset, -other.angles.y), reach, collider.halfSize);
    push = turn(push, other.angles.y);
    return {push.x, 0, push.y};
}

// The same for all of an entity. Only what is between these heights above the position is in the way.
static glm::vec3 pushOut(const entt::registry& registry, glm::vec3 position, float radius, float from, float to,
                         entt::entity entity, const Transform& other, const Collider& collider) {
    const glm::vec3 whole = pushOut(position, radius, other, collider);
    const Blocks* blocks = registry.try_get<Blocks>(entity);
    if (!blocks || whole == glm::vec3(0)) return whole;

    glm::vec2 start = turn({position.x - other.position.x, position.z - other.position.z}, -other.angles.y), now = start;
    const float feet = position.y - other.position.y;
    for (const Block& block : *blocks->list) {
        if (block.center.y + block.size.y / 2 <= feet + from || block.center.y - block.size.y / 2 >= feet + to) continue;
        const glm::vec2 middle(block.center.x, block.center.z);
        now += pushOut(now - middle, radius, glm::vec2(block.size.x, block.size.z) / 2.0f);
    }
    const glm::vec2 push = turn(now - start, other.angles.y);
    return {push.x, 0, push.y};
}

void collide(entt::registry& registry, entt::entity mover) {
    glm::vec3& position = registry.get<Transform>(mover).position;
    float radius = registry.get<Collider>(mover).radius;
    // More than once, because leaving one thing can push us into the next, as in a corner.
    const std::vector<entt::entity> others = thingsNear(registry, position, radius + 2); // a bit further, because it can be pushed there
    for (int i = 0; i < 3; ++i)
        for (entt::entity other : others)
            if (const Collider& collider = registry.get<Collider>(other); other != mover && collider.solid)
                position += pushOut(registry, position, radius, stepHeight, bodyHeight, other, registry.get<Transform>(other), collider);
}

bool isFree(entt::registry& registry, entt::entity entity, glm::vec3 position, float from, float to) {
    float radius = registry.get<Collider>(entity).radius;
    for (entt::entity other : thingsNear(registry, position, radius))
        if (other != entity && registry.get<Collider>(other).solid && touches(registry, position, radius, other, from, to)) return false;
    return true;
}

bool touches(const entt::registry& registry, glm::vec3 position, float radius, entt::entity other, float from, float to) {
    return pushOut(registry, position, radius, from, to, other, registry.get<Transform>(other), registry.get<Collider>(other)) != glm::vec3(0);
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
