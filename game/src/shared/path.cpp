#include "path.h"
#include "building.h"
#include "components.h"
#include "items.h"
#include "movement.h"
#include <algorithm>
#include <engine/physics/collider.h>
#include <engine/scene/components.h>
#include <limits>
#include <queue>

static const float cellSize = 0.5f; // units
static const int middle = int(mapSize / cellSize / 2), side = 2 * middle + 1; // cells

// What we know about one cell of the grid.
struct Cell {
    float cost = std::numeric_limits<float>::infinity(); // units to walk from the start, as far as we know
    int from = -1;                                       // the cell before it on that way
    bool done = false;
    enum { Unknown, Open, Blocked } state = Unknown; // asked only once, because it looks at everything on the map
};

static glm::vec3 positionOf(int cell) { return {float(cell % side - middle) * cellSize, 0, float(cell / side - middle) * cellSize}; }

static float distance(glm::vec3 a, glm::vec3 b) { return glm::length(glm::vec2(a.x - b.x, a.z - b.z)); }

// Away says how far a point is from the goal, and he has to stay at least that far from it.
template <typename Away>
static std::optional<std::vector<glm::vec3>> search(entt::registry& registry, entt::entity walker, Away away, float least) {
    const float close = 1;         // units. This close is best
    const float most = reach - 0.4f; // but if something is around it, this is still fine
    const int mostCells = 4000;    // then give up, or it takes too long

    glm::vec3 position = registry.get<Transform>(walker).position;
    auto tooFar = [&](glm::vec3 point) { return away(point) < least ? 1000.0f : away(point); }; // too close is no good either
    if (tooFar(position) <= close) return std::vector<glm::vec3>();

    std::vector<Cell> cells(side * side);
    auto isOpen = [&](int x, int z) {
        if (x < 0 || z < 0 || x >= side || z >= side) return false;
        Cell& cell = cells[z * side + x];
        if (cell.state == Cell::Unknown) {
            glm::vec3 point = positionOf(z * side + x);
            cell.state = clampToMap(point) == point && isFree(registry, walker, point) ? Cell::Open : Cell::Blocked;
        }
        return cell.state == Cell::Open;
    };

    // Always continue at the cell with the shortest way through it: what we walked so far, plus at least a straight line to the goal.
    using Next = std::pair<float, int>; // that length, and the cell
    std::priority_queue<Next, std::vector<Next>, std::greater<Next>> open;
    glm::ivec2 first = glm::clamp(glm::ivec2(glm::round(glm::vec2(position.x, position.z) / cellSize)) + middle, 0, side - 1);
    const int start = first.y * side + first.x;
    cells[start].cost = 0;
    open.push({0.0f, start});

    int best = start; // the best to stop at
    for (int looked = 0; !open.empty() && looked < mostCells;) {
        int now = open.top().second;
        open.pop();
        if (cells[now].done) continue; // we found a shorter way to it in the meantime
        cells[now].done = true;
        ++looked;
        if (tooFar(positionOf(now)) < tooFar(positionOf(best))) best = now;
        if (tooFar(positionOf(best)) <= close) break;

        int x = now % side, z = now / side;
        for (int dz = -1; dz <= 1; ++dz)
            for (int dx = -1; dx <= 1; ++dx) {
                if (!isOpen(x + dx, z + dz)) continue;
                if (dx != 0 && dz != 0 && (!isOpen(x + dx, z) || !isOpen(x, z + dz))) continue; // don't cut a corner
                int other = (z + dz) * side + x + dx;
                float cost = cells[now].cost + cellSize * glm::length(glm::vec2(dx, dz));
                if (cost >= cells[other].cost) continue;
                cells[other].cost = cost;
                cells[other].from = now;
                open.push({cost + away(positionOf(other)), other});
            }
    }
    if (tooFar(positionOf(best)) > most) return {};

    std::vector<glm::vec3> path;
    for (int cell = best; cell != start; cell = cells[cell].from) path.push_back(positionOf(cell));
    std::reverse(path.begin(), path.end());
    return path;
}

std::optional<std::vector<glm::vec3>> findPath(entt::registry& registry, entt::entity walker, glm::vec3 place) {
    return search(registry, walker, [&](glm::vec3 point) { return distance(point, place); }, 0);
}

std::optional<std::vector<glm::vec3>> findPathTo(entt::registry& registry, entt::entity walker, entt::entity thing) {
    const Transform& transform = registry.get<Transform>(thing);
    const Collider* collider = registry.try_get<Collider>(thing);
    const Collider shape = collider ? *collider : Collider{};
    float least = registry.all_of<Blueprint>(thing) ? registry.get<Collider>(walker).radius + 0.1f : 0;
    return search(registry, walker, [&](glm::vec3 point) { return distanceTo(point, transform, shape); }, least);
}
