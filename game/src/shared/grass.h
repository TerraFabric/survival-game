#pragma once
#include <engine/renderer/image.h>
#include <glm/glm.hpp>

// The ground of the map. For now it is one picture of 64 x 64 units around the middle, and next to it comes its mirror image, again and again.
// Grass grows where it is green.
glm::vec3 groundColor(glm::vec3 position);
Image groundPiece(glm::ivec2 place, int size); // a square of this many units. The place is its corner with the lowest x and z, in units
bool isGreen(glm::vec3 color); // and not a path, a puddle or a flower

// Some patches have high grass, with a clear border: 0 is outside of them, and inside it goes from 0.4 to 1 in the middle.
// It doesn't know about paths.
float highGrass(glm::vec3 position);

// How deep someone stands in high grass: 0 is short grass or none, 1 is the highest.
float grassAt(glm::vec3 position);
