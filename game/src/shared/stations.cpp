#include "stations.h"
#include "items.h"
#include <engine/physics/collider.h>
#include <engine/scene/components.h>
#include <stdexcept>

static std::vector<StationType> types; // in the order of the file

void loadStations() {
    types.clear();
    readDataFile("stations.json", [](Entry& entry) { types.push_back({entry.id, entry.text("name"), readShape(entry)}); });
}

int stationTypeCount() { return int(types.size()); }
const StationType& typeOf(StationId id) { return types[int(id)]; }

StationId findStation(const std::string& id) {
    for (int i = 0; i < stationTypeCount(); ++i)
        if (types[i].id == id) return StationId(i);
    throw std::runtime_error("There is no station \"" + id + "\" in stations.json");
}

void addStation(entt::registry& registry, StationId id, glm::vec3 position, float angle) {
    glm::vec2 halfSize(0); // around all boxes, so nobody can walk through it
    for (const Box& box : typeOf(id).shape)
        halfSize = glm::max(halfSize, glm::abs(glm::vec2(box.center.x, box.center.z)) + glm::vec2(box.size.x, box.size.z) / 2.0f);

    entt::entity station = registry.create();
    registry.emplace<Transform>(station, position, glm::vec3(0, angle, 0));
    registry.emplace<Station>(station, id);
    registry.emplace<Collider>(station, Collider{.halfSize = halfSize});
}

bool stationInReach(const entt::registry& registry, entt::entity player, StationId id) {
    for (auto [entity, transform, station] : registry.view<const Transform, const Station>().each())
        if (station.id == id && isInReach(registry, player, entity)) return true;
    return false;
}
