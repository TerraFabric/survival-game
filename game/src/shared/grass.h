#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>

bool isGreen(glm::vec3 color); // and not a flower

// Some patches have high grass, with a clear border: 0 is outside of them, and inside it goes from 0.4 to 1 in the middle.
// It doesn't know what the ground is, and only grows where that says "high", see ground.h.
float highGrass(glm::vec3 position);

// How deep someone stands in high grass: 0 is short grass or none, 1 is the highest.
float grassAt(const entt::registry& registry, glm::vec3 position);
