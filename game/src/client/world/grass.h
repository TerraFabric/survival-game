#pragma once
#include <engine/renderer/image.h>
#include <engine/renderer/mesh.h>

// Upright blades wherever the ground image is green, for ground of size x size units
// around the middle of the world. Each blade takes the color of the ground it stands on,
// except in the patches of high grass, which have their own colors.
std::vector<Vertex> makeGrass(const Image& ground, float size);
Image paintGround(Image ground, float size); // the same ground, but darker under the high grass
