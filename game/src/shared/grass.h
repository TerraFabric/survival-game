#pragma once
#include <engine/renderer/image.h>
#include <glm/glm.hpp>

// The ground of the whole map, painted in one piece. Grass grows where it is green.
const Image& groundImage();
glm::vec3 groundColor(glm::vec3 position);
bool isGreen(glm::vec3 color); // and not a path, a puddle or a flower

// Some patches have high grass, with a clear border: 0 is outside of them, and inside it goes from 0.4 to 1 in the middle.
// It doesn't know about paths.
float highGrass(glm::vec3 position);

// How deep someone stands in high grass: 0 is short grass or none, 1 is the highest.
float grassAt(glm::vec3 position);
