#pragma once
#include "shape.h"
#include <entt/entt.hpp>
#include <string>
#include <vector>

// Places where some things are made, such as an anvil. The types come from assets/data/stations.json.

struct StationType {
    std::string id, name;
    std::vector<Box> shape;
};

// The place of a type in the list.
enum class StationId : int {};

void loadStations(); // before anything else here. Throws if there is a mistake in the file
int stationTypeCount();
const StationType& typeOf(StationId id);
StationId findStation(const std::string& id); // throws if there is no such type

// On an object in the world.
struct Station {
    StationId id;
};
void addStation(entt::registry& registry, StationId id, glm::vec3 position, float angle = 0);
bool stationInReach(const entt::registry& registry, entt::entity player, StationId id);
