#pragma once
#include "map_things.h"
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <string>
#include <vector>

// The forest brush of the map editor. The same place always gets the same trees, so going over it again doesn't make it denser.

struct ForestPart {
    MapThing thing;
    float amount; // on 100 square units, if nothing is in the way
};
struct ForestType {
    std::string name;
    std::vector<ForestPart> parts; // always all trees, plants and other wild things, in the same order
};
std::vector<ForestType> readForests(); // from assets/data/forests.json. Throws if there is a mistake in it

// In a circle, but only on grass and not in or next to a building.
void plantForest(entt::registry& registry, const std::vector<ForestPart>& parts, glm::vec2 middle, float radius);
void clearForest(entt::registry& registry, glm::vec2 middle, float radius); // all wild things
