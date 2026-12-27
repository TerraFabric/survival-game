#include "plants.h"
#include <stdexcept>

static std::vector<PlantType> types; // in the order of the file

void loadPlants() {
    types.clear();
    readDataFile("plants.json", [](Entry& entry) {
        types.push_back({entry.id, entry.text("name"), entry.number("seconds"), readParts(entry, "gives"), readAccidents(entry, "accidents"), entry.number("minutes"),
                         entry.text("ripeModel"), entry.text("pickedModel")});
    });
}

int plantTypeCount() { return int(types.size()); }
const PlantType& typeOf(PlantId id) { return types[int(id)]; }

PlantId findPlant(const std::string& id) {
    for (int i = 0; i < plantTypeCount(); ++i)
        if (types[i].id == id) return PlantId(i);
    throw std::runtime_error("There is no plant \"" + id + "\" in plants.json");
}

std::string pickProblem(const entt::registry& registry, entt::entity player, entt::entity plant) {
    if (!registry.get<Plant>(plant).isRipe()) return "There is nothing on it now. It grows back";
    return isInReach(registry, player, plant) ? "" : "Too far away";
}

void pick(entt::registry& registry, entt::entity player, entt::entity entity) {
    Plant& plant = registry.get<Plant>(entity);
    plant.left = typeOf(plant.id).minutes * 60;
    for (const Work::Part& part : typeOf(plant.id).gives)
        for (entt::entity item : addItems(registry, part.item, part.count)) store(registry, player, item);
}

bool growPlants(entt::registry& registry, float seconds) {
    bool changed = false;
    for (auto [entity, plant] : registry.view<Plant>().each()) {
        if (plant.isRipe()) continue;
        plant.left -= seconds;
        changed |= plant.isRipe();
    }
    return changed;
}
