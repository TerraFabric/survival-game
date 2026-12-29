#pragma once
#include <engine/renderer/image.h>
#include <engine/renderer/mesh.h>

// Upright blades wherever this piece of ground is green. It covers size x size units, and the corner is where it begins in the world,
// at its lowest x and z. The blades are placed from that corner. Each blade takes the color of the ground it stands on,
// except in the patches of high grass, which have their own colors.
// It doesn't grow in the covered places, such as below a floor: rectangles, each with its lowest x and z, and then its highest.
std::vector<Vertex> makeGrass(const Image& ground, glm::vec2 corner, float size, const std::vector<glm::vec4>& covered);
Image paintGround(Image ground, glm::vec2 corner, float size); // the same ground, but darker under the high grass
