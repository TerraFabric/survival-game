#pragma once
#include <engine/renderer/ui.h>
#include <entt/entt.hpp>

// Above the player's head while he does something that takes time: the name of the step, and how far it is.
void drawTaskBar(Ui& ui, const entt::registry& registry, entt::entity player, glm::ivec2 windowSize);
