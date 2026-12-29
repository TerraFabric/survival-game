#pragma once
#include "shared/ground.h"
#include <engine/renderer/image.h>
#include <engine/renderer/mesh.h>
#include <vector>

// Upright blades wherever grass grows on this piece of ground. It covers size x size units, and the corner is where it begins in the world,
// at its lowest x and z. The blades are placed from that corner. Each blade takes the color of the ground it stands on,
// except in the patches of high grass, which have their own colors.
// It doesn't grow in the covered places, such as below a floor: rectangles, each with its lowest x and z, and then its highest.
std::vector<Vertex> makeGrass(const GroundPiece& piece, glm::vec2 corner, float size, const std::vector<glm::vec4>& covered);
void darkenBelowGrass(GroundPiece& piece, glm::vec2 corner, float size); // only below the high grass
