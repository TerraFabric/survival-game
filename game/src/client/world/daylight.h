#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>

// Moves the sun, or the moon at night, and gives the light, the fog and what he can't see the colors of this hour.
void shine(entt::registry& registry, float hour);

glm::vec3 paperLight(float dark); // for the interface: a bit darker in the dark, from 0 to 1, or it would be too bright
