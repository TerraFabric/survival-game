#pragma once
#include <engine/renderer/particles.h>
#include <entt/entt.hpp>

// What flies around in the world. Each is only a few bursts of particles, so new ones are easy to add here.

// Direction: the way the tree leans, as in Tree. The chips fly the other way, to who hit it.
void treeIsHit(Particles& particles, glm::vec3 tree, float direction);
void treeLands(Particles& particles, glm::vec3 tree, float direction);
void bleeds(Particles& particles, glm::vec3 feet, float direction); // someone who is hit. The drops fly in this direction
void walkThroughGrass(Particles& particles, entt::registry& registry, float seconds); // every frame, for all players
