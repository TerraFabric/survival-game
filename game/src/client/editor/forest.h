#pragma once
#include "map_things.h"
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <vector>

// The forest brush of the map editor. The same place always gets the same trees, so going over it again doesn't make it denser.

struct ForestPart {
    MapThing thing;
    float amount; // on 100 square units, if nothing is in the way
};
std::vector<ForestPart> forestParts(); // all trees, plants and other wild things, with amounts for a usual forest

// In a circle, but only on grass and not in or next to a building.
void plantForest(entt::registry& registry, const std::vector<ForestPart>& parts, glm::vec2 middle, float radius);
void clearForest(entt::registry& registry, glm::vec2 middle, float radius); // all wild things
