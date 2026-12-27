#pragma once
#include <entt/entt.hpp>

void followPlayer(entt::registry& registry);
void zoomCamera(entt::registry& registry, int steps, float seconds); // the steps are turns of the mouse wheel
