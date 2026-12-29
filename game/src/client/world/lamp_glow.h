#pragma once
#include <engine/renderer/particles.h>
#include <entt/entt.hpp>

class Renderer;

// How burning lamps look: their light on the world, with a flicker, and the flames, sparks and smoke of the open ones.

void burn(entt::registry& registry, Particles& particles, float hour, float seconds); // every frame, after the players have moved
void drawLampLight(Renderer& renderer, const entt::registry& registry, float time);
