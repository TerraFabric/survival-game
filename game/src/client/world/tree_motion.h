#pragma once
#include <entt/entt.hpp>

// Shakes the trees that are hit, and lets the felled ones fall. Only for the screen: the rules know nothing about it.
void moveTrees(entt::registry& registry, float seconds);
