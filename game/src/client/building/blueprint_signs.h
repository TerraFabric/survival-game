#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>

class Ui;

// A hammer above every blueprint, as a reminder of what is still to be built. Yellow while materials are missing,
// green when it can be built. Those that the player placed stay at the edge of the screen when they are outside of it.
// Time is in seconds, and moves the signs up and down.
void drawBlueprintSigns(Ui& ui, const entt::registry& registry, entt::entity player, glm::ivec2 windowSize, float time);
