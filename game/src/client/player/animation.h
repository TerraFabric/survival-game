#pragma once
#include <entt/entt.hpp>

// Plays the clip that fits what each player is doing, and turns him smoothly to where he faces.
void animatePlayers(entt::registry& registry, float seconds);
