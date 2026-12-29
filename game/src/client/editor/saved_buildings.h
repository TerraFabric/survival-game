#pragma once
#include <engine/scene/components.h>
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <string>
#include <vector>

// Whole buildings that the map editor can place again and again. Each is a file in assets/data/saved_buildings, written like a saved world,
// with its middle at 0, 0. A copy is only normal things and painted ground: once it is there, nothing knows where it came from.

const float largestSaved = 64; // units, for each side

struct CopyPlace {
    glm::ivec2 middle{0}; // x and z. Whole units, so its walls stay on the grid
    int turns = 0;        // quarters
};

std::vector<std::string> savedBuildings(); // their names, from A to Z
std::string nameProblem(const std::string& name); // the name is also the one of the file. Empty if it is good
// Everything between two corners, on all floors. Wild grass is left out, so a copy keeps the ground that is there. These two throw.
void saveBuilding(const entt::registry& world, glm::vec2 low, glm::vec2 high, const std::string& name);
void readBuilding(const std::string& name, entt::registry& building); // into an empty registry

Transform placeInCopy(const Transform& transform, CopyPlace place); // where a thing of the building goes
std::string copyProblem(const entt::registry& world, const entt::registry& building, CopyPlace place); // empty if it can be there
// Clears: removes the trees and plants where the building will be. The world has to be loaded there.
void addCopy(entt::registry& world, const entt::registry& building, CopyPlace place, bool clears);
