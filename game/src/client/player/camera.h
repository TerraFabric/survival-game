#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>

void followPlayer(entt::registry& registry, glm::vec3 position); // where the player is drawn
void zoomCamera(entt::registry& registry, int steps, float seconds); // the steps are turns of the mouse wheel
