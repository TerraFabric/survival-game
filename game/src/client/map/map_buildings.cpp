#include "map_buildings.h"
#include "shared/building.h"
#include "shared/data_file.h"
#include "shared/items.h"
#include <algorithm>
#include <stdexcept>

static std::vector<MapBuilding> kinds; // in the order of the file

static bool isBuilding(const std::string& id) {
    for (int i = 0; i < buildingTypeCount(); ++i)
        if (typeOf(BuildingId(i)).id == id) return true;
    return false;
}

void loadMapBuildings() {
    kinds.clear();
    readDataFile("map_buildings.json", [](Entry& entry) {
        MapBuilding kind{entry.text("name"), entry.color(entry.get("color", Json::List)), entry.texts("has")};
        for (const std::string& id : kind.has)
            if (!isBuilding(id)) findItem(id); // throws if it isn't an item either
        kinds.push_back(std::move(kind));
    });
    if (kinds.empty() || !kinds.back().has.empty()) throw std::runtime_error("The last kind in map_buildings.json is for everything else, so it can't have \"has\"");
}

const std::vector<MapBuilding>& mapBuildings() { return kinds; }

const MapBuilding& mapBuildingWith(const std::set<std::string>& things) {
    return *std::find_if(kinds.begin(), kinds.end(), [&](const MapBuilding& kind) {
        return std::all_of(kind.has.begin(), kind.has.end(), [&](const std::string& id) { return things.contains(id); });
    });
}
