#pragma once
#include "shared/ground.h"
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <vector>

// The road tool of the map editor. A road is only painted ground with white lines on it: once it is there, nothing knows that it was one.

struct Road {
    enum Line { None, Dashed, Solid };
    GroundId ground;
    float width = 7; // units, from side to side, without the sidewalks
    GroundId sidewalk;
    float sidewalkWidth = 2; // of each one. 0 for none
    int line = Dashed;       // in the middle, a Line
};

// A finer line through these points, straight or as a smooth curve. Points are x and z, and no two after each other are the same.
std::vector<glm::vec2> wayThrough(const std::vector<glm::vec2>& points, bool curved);
float halfWidth(const Road& road); // with a sidewalk
// Where it crosses ground of the same kind, that goes on without lines or sidewalks. The world has to be loaded there.
void layRoad(entt::registry& registry, const Road& road, const std::vector<glm::vec2>& way);
void clearWay(entt::registry& registry, const std::vector<glm::vec2>& way, float distance); // removes trees and plants
