#pragma once
#include "shared/commands.h"
#include <entt/entt.hpp>

// How many of the stack this really moves: what he asked for, as far as they are there and fit.
int moveCount(const entt::registry& registry, entt::entity player, const ItemAction& action);
