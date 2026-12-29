#pragma once
#include "shared/building.h"
#include <engine/renderer/particles.h>
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <optional>

// What flies around in the world. Each is only a few bursts of particles, so new ones are easy to add here.

// Direction: the way the tree leans, as in Tree. The chips fly the other way, to who hit it.
// Leaves: their color, if it has any.
void treeIsHit(Particles& particles, glm::vec3 tree, float direction, std::optional<glm::vec3> leaves);
void treeLands(Particles& particles, glm::vec3 tree, float direction, std::optional<glm::vec3> leaves);
void bleeds(Particles& particles, glm::vec3 feet, float direction); // someone who is hit. The drops fly in this direction
void glassBreaks(Particles& particles, const Transform& wall, const Block& glass);
void doorIsHit(Particles& particles, glm::vec3 door, bool breaks); // splinters
void walkThroughGrass(Particles& particles, entt::registry& registry, float seconds); // every frame, for all players
