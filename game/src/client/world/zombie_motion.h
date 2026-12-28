#pragma once
#include "shared/zombies.h"
#include <engine/renderer/particles.h>

void setState(entt::registry& registry, entt::entity zombie, const ZombieState& state); // what the server says, 20 times per second

// Plays the clip that fits what each zombie is doing, and draws it moving smoothly in between.
void animateZombies(entt::registry& registry, Particles& particles, float seconds);
