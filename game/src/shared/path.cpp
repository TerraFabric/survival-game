#include "path.h"
#include "building.h"
#include "components.h"
#include "items.h"
#include "movement.h"
#include "storeys.h"
#include <algorithm>
#include <engine/physics/collider.h>
#include <engine/physics/near.h>
#include <engine/scene/components.h>
#include <limits>
#include <queue>

static const float cellSize = 0.5f; // units
static const int middle = 64, side = 2 * middle + 1; // cells. The grid has the walker in its middle, so it goes 32 units to each side
static const int oneStorey = side * side, all = oneStorey * (mostStoreys + 1); // the cells of each storey come after those of the one below it

// What we know about one cell of the grid.
struct Cell {
    float cost = std::numeric_limits<float>::infinity(); // units to walk from the start, as far as we know
    int from = -1;                                       // the cell before it on that way
    float height = 0;                                    // of the floor or the earth there
    float slows = 0;                                     // what a step onto it costs more, as if it was this much longer
    bool done = false;
    enum { Unknown, Open, Blocked } state = Unknown;
};

// The number of a storey for the grid. Stairs belong to the one below, up to their very top.
static int layerOf(float height) { return glm::clamp(int((height + 0.1f) / storeyHeight), 0, mostStoreys); }

// Start: the place of the cell in the middle, in cells from the middle of the map.
static glm::vec3 positionOf(int cell, float height, glm::ivec2 start) {
    cell %= oneStorey;
    return {float(start.x + cell % side - middle) * cellSize, height, float(start.y + cell / side - middle) * cellSize};
}

// What is at each place of the grid, seen from above. Found once for each search, because asking everything on the map for every cell takes far too long.
struct Column {
    std::vector<float> tops;         // of floors and stairs, besides the earth
    std::vector<entt::entity> solid; // what could be in his way here
};

static std::vector<Column> lookAtMap(const entt::registry& registry, float radius, glm::ivec2 start) {
    std::vector<Column> columns(oneStorey);
    auto forEachAround = [&](glm::vec3 place, float far, auto call) {
        const glm::ivec2 low = glm::max(glm::ivec2(glm::floor(glm::vec2(place.x - far, place.z - far) / cellSize)) - start + middle, 0);
        const glm::ivec2 high = glm::min(glm::ivec2(glm::ceil(glm::vec2(place.x + far, place.z + far) / cellSize)) - start + middle, side - 1);
        for (int z = low.y; z <= high.y; ++z)
            for (int x = low.x; x <= high.x; ++x) call(z * side + x);
    };
    for (entt::entity entity : thingsNear(registry, positionOf(middle * side + middle, 0, start), middle * cellSize + radius)) {
        const Transform& transform = registry.get<Transform>(entity);
        const Collider& collider = registry.get<Collider>(entity);
        const float far = collider.halfSize.x + collider.halfSize.y + collider.radius;
        if (collider.solid) forEachAround(transform.position, far + radius, [&](int cell) { columns[cell].solid.push_back(entity); });
        if (const Building* building = registry.try_get<Building>(entity); building && (typeOf(building->id).floor || typeOf(building->id).stairs))
            forEachAround(transform.position, far, [&](int cell) {
                if (const std::optional<float> top = topAt(transform, typeOf(building->id), positionOf(cell, 0, start))) columns[cell].tops.push_back(*top);
            });
    }
    return columns;
}

// As far as the hands are concerned: on the ground, and too far up or down counts more.
static float further(float onGround, float upAndDown) { return onGround + 2 * glm::max(glm::abs(upAndDown) - 1, 0.0f); }

// For someone who looks for a way, doors are open. He opens them when he gets there.
// For who climbs, there is also nothing below the windows.
class OpenDoors {
public:
    OpenDoors(entt::registry& registry, bool climbs) : registry(registry) {
        for (auto [entity, building, door, blocks] : registry.view<const Building, const Door, Blocks>().each()) blocks.list = &typeOf(building.id).blocks;
        if (!climbs) return;
        for (auto [entity, building, blocks] : registry.view<const Building, const Vaultable, Blocks>().each()) {
            blocks.list = &typeOf(building.id).climbable;
            walls.push_back(entity);
        }
    }
    ~OpenDoors() {
        for (entt::entity wall : walls) setBlocks(registry, wall);
        for (auto [entity, door] : registry.view<const Door>().each()) setBlocks(registry, entity);
    }
    OpenDoors(const OpenDoors&) = delete;
    OpenDoors& operator=(const OpenDoors&) = delete;

private:
    entt::registry& registry;
    std::vector<entt::entity> walls;
};

// Away says how far a point is from the goal, and he has to stay at least that far from it.
template <typename Away>
static std::optional<std::vector<glm::vec3>> search(entt::registry& registry, entt::entity walker, Away away, float least, bool climbs) {
    const float close = 1;         // units. This close is best
    const float most = reach - 0.4f; // but if something is around it, this is still fine
    const int mostCells = 20000;   // then give up, or it takes too long

    glm::vec3 position = registry.get<Transform>(walker).position;
    auto tooFar = [&](glm::vec3 point) { return away(point) < least ? 1000.0f : away(point); }; // too close is no good either
    if (tooFar(position) <= close) return std::vector<glm::vec3>();

    const OpenDoors doors(registry, climbs);
    const float radius = registry.get<Collider>(walker).radius;
    const glm::ivec2 middleCell(glm::round(glm::vec2(position.x, position.z) / cellSize));
    const std::vector<Column> columns = lookAtMap(registry, radius, middleCell);
    std::vector<Cell> cells(all);
    // It takes a zombie a while to climb or to break something. In units that it could walk in that time.
    auto slowsAt = [&](const Column& column, glm::vec3 point) {
        const float climbing = 1.5f, glass = 4, door = 10;
        float most = 0;
        for (entt::entity entity : column.solid) {
            const Transform& place = registry.get<Transform>(entity);
            const Building* building = registry.try_get<Building>(entity);
            if (!building || glm::abs(place.position.y - point.y) > 1 || distanceTo(point, place, registry.get<Collider>(entity)) > radius) continue;
            const Door* isDoor = registry.try_get<Door>(entity);
            const Glass* isGlass = registry.try_get<Glass>(entity);
            if (isDoor && !isDoor->open) most = glm::max(most, door);
            else if (isGlass && isGlass->isInTheWay()) most = glm::max(most, glass);
            else if (registry.all_of<Vaultable>(entity) && !typeOf(building->id).opening.empty()) most = glm::max(most, climbing);
        }
        return most;
    };
    // The cell he gets to with a step from this height, or -1 if he can't stand there.
    auto stepTo = [&](int x, int z, float height) {
        if (x < 0 || z < 0 || x >= side || z >= side) return -1;
        const Column& column = columns[z * side + x];
        glm::vec3 point = positionOf(z * side + x, 0, middleCell); // on the highest thing that he can step on, as in groundUnder
        for (float top : column.tops)
            if (top <= height + stepHeight) point.y = glm::max(point.y, top);
        if (point.y < height - stepHeight) return -1; // he would fall
        const int number = layerOf(point.y) * oneStorey + z * side + x;
        Cell& cell = cells[number];
        if (cell.state == Cell::Unknown) {
            cell.height = point.y;
            const bool blocked = std::any_of(column.solid.begin(), column.solid.end(), [&](entt::entity other) { return touches(registry, point, radius, other); });
            cell.state = clampToMap(point) == point && !blocked ? Cell::Open : Cell::Blocked;
            if (climbs && !blocked) cell.slows = slowsAt(column, point);
        }
        return cell.state == Cell::Open ? number : -1;
    };

    // Always continue at the cell with the shortest way through it: what we walked so far, plus at least a straight line to the goal.
    using Next = std::pair<float, int>; // that length, and the cell
    std::priority_queue<Next, std::vector<Next>, std::greater<Next>> open;
    const int start = layerOf(position.y) * oneStorey + middle * side + middle;
    cells[start].cost = 0;
    cells[start].height = position.y;
    open.push({0.0f, start});

    int best = start; // the best to stop at
    auto placeOf = [&](int cell) { return positionOf(cell, cells[cell].height, middleCell); };
    for (int looked = 0; !open.empty() && looked < mostCells;) {
        int now = open.top().second;
        open.pop();
        if (cells[now].done) continue; // we found a shorter way to it in the meantime
        cells[now].done = true;
        ++looked;
        if (tooFar(placeOf(now)) < tooFar(placeOf(best))) best = now;
        if (tooFar(placeOf(best)) <= close) break;

        const int x = now % oneStorey % side, z = now % oneStorey / side;
        const float height = cells[now].height;
        for (int dz = -1; dz <= 1; ++dz)
            for (int dx = -1; dx <= 1; ++dx) {
                if (dx == 0 && dz == 0) continue;
                const int other = stepTo(x + dx, z + dz, height);
                if (other < 0) continue;
                if (dx != 0 && dz != 0 && (stepTo(x + dx, z, height) < 0 || stepTo(x, z + dz, height) < 0)) continue; // don't cut a corner
                float cost = cells[now].cost + cellSize * glm::length(glm::vec2(dx, dz)) + cells[other].slows;
                if (cost >= cells[other].cost) continue;
                cells[other].cost = cost;
                cells[other].from = now;
                open.push({cost + away(placeOf(other)), other});
            }
    }
    if (tooFar(placeOf(best)) > most) return {};

    std::vector<glm::vec3> path;
    for (int cell = best; cell != start; cell = cells[cell].from) path.push_back(placeOf(cell));
    std::reverse(path.begin(), path.end());
    return path;
}

std::optional<std::vector<glm::vec3>> findPath(entt::registry& registry, entt::entity walker, glm::vec3 place, bool climbs) {
    return search(registry, walker, [&](glm::vec3 point) { return further(glm::length(glm::vec2(point.x - place.x, point.z - place.z)), point.y - place.y); }, 0, climbs);
}

std::optional<std::vector<glm::vec3>> findPathTo(entt::registry& registry, entt::entity walker, entt::entity thing) {
    const Transform& transform = registry.get<Transform>(thing);
    const Collider* collider = registry.try_get<Collider>(thing);
    const Collider shape = collider ? *collider : Collider{};
    const float height = standingHeight(registry, thing);
    const Blueprint* blueprint = registry.try_get<Blueprint>(thing);
    const bool inTheWay = blueprint && !typeOf(blueprint->id).floor && !typeOf(blueprint->id).overhead;
    float least = inTheWay ? registry.get<Collider>(walker).radius + 0.1f : 0;
    return search(registry, walker, [&](glm::vec3 point) { return further(distanceTo(point, transform, shape), point.y - height); }, least, false);
}
