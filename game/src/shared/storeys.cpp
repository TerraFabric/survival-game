#include "storeys.h"
#include <algorithm>
#include <engine/physics/near.h>

int storeyAt(float height) { return std::clamp(int(glm::floor(height / storeyHeight + 0.3f)), 0, mostStoreys); }

// A point as the building sees it, as if it was at 0 and not turned.
static glm::vec3 seenFrom(const Transform& building, glm::vec3 point) {
    const glm::vec3 way = point - building.position;
    const float c = glm::cos(building.angles.y), s = glm::sin(building.angles.y);
    return {c * way.x - s * way.z, way.y, s * way.x + c * way.z};
}

std::optional<float> topAt(const Transform& transform, const BuildingType& type, glm::vec3 position) {
    const float gap = 0.01f; // for rounding, or he could fall between two floors
    if (!type.floor && !type.stairs) return {};
    const glm::vec3 place = seenFrom(transform, position);
    const glm::vec2 half = type.collider.halfSize;
    if (glm::abs(place.x) > half.x + gap || glm::abs(place.z) > half.y + gap) return {};
    if (type.floor) return transform.position.y + type.top;
    // Stairs begin at their front, which is +z. For walking, they are a slope.
    return transform.position.y + storeyHeight * glm::clamp((half.y - place.z) / (2 * half.y), 0.0f, 1.0f);
}

Ground groundUnder(const entt::registry& registry, glm::vec3 position) {
    Ground ground;
    for (entt::entity entity : thingsNear(registry, position, 0)) {
        const Building* building = registry.try_get<Building>(entity);
        if (!building) continue;
        const std::optional<float> top = topAt(registry.get<Transform>(entity), typeOf(building->id), position);
        if (top && *top <= position.y + stepHeight && *top > ground.height) ground = {*top, entity};
    }
    return ground;
}

// Is there something of this kind that begins at this height, and is not further from the point than this?
template <typename Fits>
static bool isClose(const entt::registry& registry, glm::vec3 point, float distance, entt::entity without, Fits fits) {
    for (entt::entity entity : thingsNear(registry, point, distance)) {
        const Building* building = registry.try_get<Building>(entity);
        if (!building) continue;
        const BuildingType& type = typeOf(building->id);
        const Transform& transform = registry.get<Transform>(entity);
        if (entity != without && fits(type) && glm::abs(transform.position.y - point.y) < 0.1f && distanceTo(point, transform, type.collider) <= distance) return true;
    }
    return false;
}

std::string supportProblem(const entt::registry& registry, BuildingId id, const Transform& place, entt::entity without) {
    if (!typeOf(id).fits.empty()) {
        const entt::entity wall = wallAround(registry, id, place);
        return wall != entt::null && wall != without ? "" : "It goes into an opening in a wall";
    }
    if (place.position.y < storeyHeight / 2) return ""; // the earth
    const glm::vec3 below(0, -storeyHeight, 0);
    auto isWall = [](const BuildingType& type) { return type.holdsUp; };
    const BuildingType& type = typeOf(id);
    if (type.floor || type.overhead) { // these reach from wall to wall
        const float furthest = 2.3f; // units from its side to the middle of the wall. So a room can be 8 units wide
        for (entt::entity entity : thingsNear(registry, place.position, furthest + type.collider.halfSize.x + type.collider.halfSize.y)) {
            const Building* building = registry.try_get<Building>(entity);
            if (!building) continue;
            const BuildingType& other = typeOf(building->id);
            const Transform& transform = registry.get<Transform>(entity);
            if (entity == without || (!other.holdsUp && !other.stairs) || glm::abs(transform.position.y + storeyHeight - place.position.y) > 0.1f) continue;
            if (distanceTo(transform.position, place, type.collider) <= furthest) return "";
        }
        return "Nothing holds it up. It needs a wall or stairs below, close to it";
    }
    // Everything else stands on a floor or a wall: its middle, and close to its corners.
    const glm::vec2 half = glm::max(type.collider.halfSize - 0.3f, 0.0f);
    const float c = glm::cos(place.angles.y), s = glm::sin(place.angles.y);
    for (glm::vec2 corner : {glm::vec2(0, 0), glm::vec2(1, 1), glm::vec2(1, -1), glm::vec2(-1, 1), glm::vec2(-1, -1)}) {
        const glm::vec2 at = corner * half;
        const glm::vec3 point = place.position + glm::vec3(c * at.x + s * at.y, 0, -s * at.x + c * at.y);
        if (!isClose(registry, point, 0.05f, without, [](const BuildingType& other) { return other.floor; })
            && !isClose(registry, point + below, 0.2f, without, isWall)) return "It needs a floor below it";
    }
    return "";
}

bool holdsSomethingUp(const entt::registry& registry, entt::entity building) {
    const glm::vec3 own = registry.get<Transform>(building).position;
    const BuildingType& type = typeOf(registry.get<Building>(building).id);
    if (!type.floor && !type.holdsUp && !type.stairs) return false;
    const float furthest = 6; // units
    auto needsIt = [&](entt::entity other, BuildingId id, const Transform& place) {
        const glm::vec3 way = place.position - own;
        if (other == building || way.y < -0.1f || way.y > storeyHeight + 0.1f || glm::length(glm::vec2(way.x, way.z)) > furthest) return false;
        return !supportProblem(registry, id, place, building).empty() && supportProblem(registry, id, place).empty();
    };
    for (entt::entity entity : thingsNear(registry, own, furthest)) {
        const Transform& transform = registry.get<Transform>(entity);
        if (const Building* other = registry.try_get<Building>(entity); other && needsIt(entity, other->id, transform)) return true;
        if (const Blueprint* other = registry.try_get<Blueprint>(entity); other && needsIt(entity, other->id, transform)) return true;
    }
    return false;
}
