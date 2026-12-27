#pragma once
#include <entt/entt.hpp>
#include <optional>

class Input;

// The angle that turns the player towards the mouse. None when the mouse is on him.
std::optional<float> angleToMouse(const entt::registry& registry, entt::entity player, const Input& input);

// Moves what he can see to where he faces, quickly but not at once. His perception decides how much that is.
void turnSight(entt::registry& registry, entt::entity player, float seconds);
