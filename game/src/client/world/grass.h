#pragma once
#include <engine/renderer/image.h>
#include <engine/renderer/mesh.h>

// Upright blades wherever the ground image is green, for ground of size x size units
// around the middle of the world. Each blade takes the color of the ground it stands on,
// except in the patches of high grass, which have their own colors.
// It doesn't grow in the covered places, such as below a floor: rectangles, each with its lowest x and z, and then its highest.
std::vector<Vertex> makeGrass(const Image& ground, float size, const std::vector<glm::vec4>& covered);
Image paintGround(Image ground, float size); // the same ground, but darker under the high grass
