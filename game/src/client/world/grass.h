#pragma once
#include <engine/renderer/image.h>
#include <engine/renderer/mesh.h>

// Upright blades wherever the ground image is green, for ground of size x size units
// around the middle of the world. Each blade takes the color of the ground it stands on.
std::vector<Vertex> makeGrass(const Image& ground, float size);
