#pragma once
#include <glm/glm.hpp>
#include <set>
#include <string>
#include <vector>

// The kinds of buildings that have their own color on the map, from assets/data/map_buildings.json. A house on the map is only walls and floors,
// so what stands in it says what it is.
struct MapBuilding {
    std::string name;
    glm::vec3 color;
    std::vector<std::string> has; // buildings and items that all have to be in it. The last kind has none, so it is for everything else
};

void loadMapBuildings(); // after the items and buildings. Throws if there is a mistake in the file
const std::vector<MapBuilding>& mapBuildings();
const MapBuilding& mapBuildingWith(const std::set<std::string>& things); // the first kind that fits
