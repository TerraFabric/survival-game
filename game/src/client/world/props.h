#pragma once
#include "shared/shape.h"
#include <engine/renderer/mesh.h>

// Placeholder shapes for things in the world. All of them stand on the ground at 0.

const glm::vec3 windmillHub(0, 4.9f, 0.55f);    // where the wheel goes on the tower
std::vector<Vertex> makeWindmill();             // the tower, facing z
std::vector<Vertex> makeWindmillWheel();        // on its own, so it can turn. Its middle is at 0
std::vector<Vertex> makeFence();                // 4 units long, along x
std::vector<Vertex> makeTree(glm::vec3 leaves); // about 5 units tall
std::vector<Vertex> makeBush(glm::vec3 leaves); // about 1 unit tall
std::vector<Vertex> makeCrate();                // 1 unit wide
std::vector<Vertex> makeShape(const std::vector<Box>& shape); // of an item or a station, from the data files
