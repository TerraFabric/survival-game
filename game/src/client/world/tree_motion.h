#pragma once
#include <engine/renderer/particles.h>
#include <entt/entt.hpp>

// Shakes the trees that are hit, and lets the felled ones fall, with flying leaves. Only for the screen: the rules know nothing about it.
void moveTrees(entt::registry& registry, Particles& particles, float seconds);
