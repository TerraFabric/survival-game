#include "forest.h"
#include "shared/building.h"
#include "shared/components.h"
#include "shared/data_file.h"
#include "shared/ground.h"
#include "shared/plants.h"
#include "shared/squares.h"
#include "shared/storeys.h"
#include "shared/trees.h"
#include <glm/gtc/constants.hpp>
#include <stdexcept>

std::vector<ForestType> readForests() {
    struct Wild {
        std::string id;
        MapThing thing;
    };
    std::vector<Wild> all;
    for (int i = 0; i < treeTypeCount(); ++i) all.push_back({typeOf(TreeId(i)).id, {MapThing::OfTree, i}});
    for (int i = 0; i < plantTypeCount(); ++i) all.push_back({typeOf(PlantId(i)).id, {MapThing::OfPlant, i}});
    all.push_back({"dark_bush", {MapThing::OfProp, Prop::DarkBush}});
    all.push_back({"stump", {MapThing::OfProp, Prop::Stump}});

    std::vector<ForestType> forests;
    readDataFile("forests.json", [&](Entry& entry) {
        ForestType forest{entry.text("name")};
        Entry amounts = entry.inside("amounts");
        for (const Wild& wild : all) forest.parts.push_back({wild.thing, amounts.has(wild.id) ? amounts.number(wild.id) : 0});
        amounts.checkNames();
        forests.push_back(forest);
    });
    if (forests.empty()) throw std::runtime_error("There is no forest in forests.json");
    return forests;
}

// Always the same number from 0 to 1 for the same place.
static float chance(glm::ivec2 cell, int salt) {
    unsigned value = unsigned(cell.x) * 374761393u + unsigned(cell.y) * 668265263u + unsigned(salt) * 2246822519u;
    value = (value ^ (value >> 13)) * 1274126177u;
    value = (value ^ (value >> 16)) * 2654435761u;
    return float((value ^ (value >> 15)) & 0xffffff) / float(0x1000000);
}

void plantForest(entt::registry& registry, const std::vector<ForestPart>& parts, glm::vec2 middle, float radius) {
    struct Taken {
        glm::vec2 place;
        float distance; // units, to the next one
    };
    const float betweenWild = 1.2f, toBuilding = 2;
    std::vector<Taken> taken;
    for (auto [entity, transform] : registry.view<const Transform>().each()) {
        const glm::vec2 place(transform.position.x, transform.position.z);
        if (glm::distance(place, middle) > radius + toBuilding) continue;
        if (isWild(registry, entity)) taken.push_back({place, betweenWild});
        else if (registry.any_of<Building, Blueprint, Prop>(entity)) taken.push_back({place, toBuilding});
    }
    auto isFree = [&](glm::vec2 place) {
        const glm::vec3 position(place.x, 0, place.y);
        if (glm::max(glm::abs(place.x), glm::abs(place.y)) > mapSize / 2 || !isAllLoadedAround(registry, position)) return false;
        for (const Taken& other : taken)
            if (glm::distance(other.place, place) < other.distance) return false;
        return typeOf(groundAt(registry, position)).grass && groundUnder(registry, position).on == entt::null;
    };
    // One in each cell of a grid, somewhere in it
    for (size_t part = 0; part < parts.size(); ++part) {
        if (parts[part].amount <= 0) continue;
        const float cell = 10 / glm::sqrt(parts[part].amount);
        const glm::ivec2 low(glm::floor((middle - radius) / cell)), high(glm::floor((middle + radius) / cell));
        for (int z = low.y; z <= high.y; ++z)
            for (int x = low.x; x <= high.x; ++x) {
                const glm::ivec2 at(x, z);
                const int salt = int(part) * 3;
                const glm::vec2 place = (glm::vec2(at) + glm::vec2(chance(at, salt), chance(at, salt + 1))) * cell;
                if (glm::distance(place, middle) > radius || !isFree(place)) continue;
                addThing(registry, parts[part].thing, {{place.x, 0, place.y}, {0, chance(at, salt + 2) * glm::two_pi<float>(), 0}}, 1);
                taken.push_back({place, betweenWild});
            }
    }
}

void clearForest(entt::registry& registry, glm::vec2 middle, float radius) {
    std::vector<entt::entity> found;
    for (auto [entity, transform] : registry.view<const Transform>().each())
        if (isWild(registry, entity) && glm::distance(glm::vec2(transform.position.x, transform.position.z), middle) <= radius) found.push_back(entity);
    for (entt::entity entity : found) removeThing(registry, entity);
}
