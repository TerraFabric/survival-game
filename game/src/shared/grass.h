#pragma once
#include <engine/renderer/image.h>
#include <glm/glm.hpp>

// The ground of the whole map, painted in one piece. Grass grows where it is green.
const Image& groundImage();
glm::vec3 groundColor(glm::vec3 position);
bool isGreen(glm::vec3 color); // and not a path, a puddle or a flower

// Grass grows higher in some patches. From about -0.7 to 0.7, and above 0 it is higher than normal.
float grassPatch(glm::vec3 position);

// How deep someone stands in high grass: 0 is short grass or none, 1 is the highest.
float grassAt(glm::vec3 position);
