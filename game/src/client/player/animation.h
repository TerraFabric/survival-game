#pragma once
#include <entt/entt.hpp>

// Plays the clip that fits what each player is doing. The blend is the same as Scene::blend.
void animatePlayers(entt::registry& registry, float blend);
