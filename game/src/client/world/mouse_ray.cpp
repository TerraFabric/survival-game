#include "mouse_ray.h"
#include "cutaway.h"
#include "shared/placing.h"
#include <engine/platform/input.h>
#include <engine/scene/components.h>
#include <limits>

static const float infinity = std::numeric_limits<float>::infinity();

MouseRay mouseRay(const entt::registry& registry, const Input& input) {
    MouseRay ray;
    for (auto [entity, center, camera] : registry.view<const Transform, const Camera>().each())
        ray = {camera.groundAt(input.mouse(), input.windowSize(), center.position), camera.back(), 1 / camera.pixelsPerUnit};
    return ray;
}

bool MouseRay::isNear(glm::vec3 position) const {
    const float far = 12; // units, more than anything is high or wide
    const glm::vec3 offset = position - ground;
    const float along = glm::dot(offset, toCamera);
    return glm::dot(offset, offset) - along * along < far * far;
}

float hitBox(const MouseRay& ray, const Transform& transform, glm::vec3 low, glm::vec3 high) {
    // Turn the line instead of the box, then the sides of the box are straight. Things here only turn around y.
    float c = glm::cos(-transform.angles.y), s = glm::sin(-transform.angles.y);
    auto turn = [&](glm::vec3 v) { return glm::vec3(c * v.x + s * v.z, v.y, -s * v.x + c * v.z); };
    glm::vec3 start = turn(ray.ground - transform.position), direction = turn(ray.toCamera);

    float enter = -infinity, leave = infinity;
    for (int axis = 0; axis < 3; ++axis) {
        float toLow = low[axis] - start[axis], toHigh = high[axis] - start[axis];
        if (glm::abs(direction[axis]) < 0.0001f) { // it runs along these two sides, so it is between them or not
            if (toLow > 0 || toHigh < 0) return -infinity;
            continue;
        }
        float a = toLow / direction[axis], b = toHigh / direction[axis];
        enter = glm::max(enter, glm::min(a, b));
        leave = glm::min(leave, glm::max(a, b));
    }
    return enter <= leave ? leave : -infinity;
}

BuildingHit hitBuilding(const MouseRay& ray, const Transform& transform, const BuildingType& type, float visibleTo) {
    BuildingHit closest{-infinity, false};
    auto compare = [&](glm::vec3 center, glm::vec3 size) {
        glm::vec3 low = center - size / 2.0f, high = center + size / 2.0f;
        const float cut = visibleTo - transform.position.y;
        if (low.y >= cut) return;
        const bool whole = high.y <= cut;
        high.y = glm::min(high.y, cut);
        float distance = hitBox(ray, transform, low, high);
        if (distance <= closest.distance) return;
        closest = {distance, whole && glm::abs(ray.at(distance).y - transform.position.y - high.y) < 0.001f};
    };
    for (const Box& box : type.shape) compare(box.center, box.size);
    if (type.door) compare(type.door->center, type.door->size); // where it is when it is closed
    return closest;
}

PointedSurface surfaceAt(const entt::registry& registry, const MouseRay& ray) {
    BuildingHit closest{-infinity, true};
    for (auto [entity, transform, building] : registry.view<const Transform, const Building>().each()) {
        if (!ray.isNear(transform.position)) continue;
        if (BuildingHit hit = hitBuilding(ray, transform, typeOf(building.id), visibleTo(registry, entity)); hit.distance > closest.distance) closest = hit;
    }
    if (closest.distance > 0 && !closest.onTop) return {ray.at(closest.distance), false};
    glm::vec3 place = closest.distance > 0 ? ray.at(closest.distance) : ray.ground + glm::vec3(0, 0.1f, 0); // a bit higher, for the floor he stands on
    place.y = surfaceUnder(registry, place);
    return {place, true};
}
