#include "engine/physics/near.h"
#include "engine/physics/collider.h"
#include "engine/scene/components.h"
#include <algorithm>
#include <map>
#include <unordered_map>
#include <utility>

using Cell = std::pair<int, int>;
static const float cellSize = 4; // units

// In the context of the registry.
struct ThingsByPlace {
    std::map<Cell, std::vector<entt::entity>> cells; // each thing is in the cell of its middle
    std::unordered_map<entt::entity, Cell> places;
    float largest = 0; // how far the largest one reaches from its middle
};

static Cell cellAt(float x, float z) { return {int(glm::floor(x / cellSize)), int(glm::floor(z / cellSize))}; }

static void forget(entt::registry& registry, entt::entity entity) {
    ThingsByPlace& things = registry.ctx().get<ThingsByPlace>();
    const auto place = things.places.find(entity);
    if (place == things.places.end()) return;
    const auto cell = things.cells.find(place->second);
    std::erase(cell->second, entity);
    if (cell->second.empty()) things.cells.erase(cell);
    things.places.erase(place);
}

static void sortIn(entt::registry& registry, entt::entity entity) {
    forget(registry, entity);
    const Collider* collider = registry.try_get<Collider>(entity);
    const Transform* transform = registry.try_get<Transform>(entity);
    if (!collider || !transform || collider->moves) return;
    ThingsByPlace& things = registry.ctx().get<ThingsByPlace>();
    const Cell cell = cellAt(transform->position.x, transform->position.z);
    things.cells[cell].push_back(entity);
    things.places[entity] = cell;
    things.largest = std::max(things.largest, collider->halfSize.x + collider->halfSize.y + collider->radius);
}

void sortByPlace(entt::registry& registry) {
    registry.ctx().emplace<ThingsByPlace>();
    registry.on_construct<Transform>().connect<&sortIn>();
    registry.on_construct<Collider>().connect<&sortIn>();
    registry.on_update<Transform>().connect<&sortIn>();
    registry.on_update<Collider>().connect<&sortIn>();
    registry.on_destroy<Transform>().connect<&forget>();
    registry.on_destroy<Collider>().connect<&forget>();
}

std::vector<entt::entity> thingsNear(const entt::registry& registry, glm::vec3 position, float distance) {
    std::vector<entt::entity> found;
    const ThingsByPlace* things = registry.ctx().find<ThingsByPlace>();
    if (!things) {
        for (entt::entity entity : registry.view<const Transform, const Collider>())
            if (!registry.get<Collider>(entity).moves) found.push_back(entity);
        return found;
    }
    const float far = distance + things->largest;
    const Cell low = cellAt(position.x - far, position.z - far), high = cellAt(position.x + far, position.z + far);
    for (int x = low.first; x <= high.first; ++x)
        for (auto cell = things->cells.lower_bound({x, low.second}); cell != things->cells.end() && cell->first <= Cell(x, high.second); ++cell)
            found.insert(found.end(), cell->second.begin(), cell->second.end());
    return found;
}
