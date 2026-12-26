#pragma once
#include <engine/renderer/mesh.h>

// Placeholder shapes for things in the world. All of them stand on the ground at 0.

std::vector<Vertex> makeWindmill();             // about 6.5 units tall, facing z
std::vector<Vertex> makeFence();                // 4 units long, along x
std::vector<Vertex> makeTree(glm::vec3 leaves); // about 5 units tall
std::vector<Vertex> makeBush(glm::vec3 leaves); // about 1 unit tall
