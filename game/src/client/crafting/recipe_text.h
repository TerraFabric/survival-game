#pragma once
#include "shared/crafting.h"

// What the right click menus say about a recipe.

std::string partsText(const std::vector<Work::Part>& parts); // such as "Plank, Nails (4)"
std::vector<std::string> recipeTip(const Recipe& recipe);    // its materials and tools

// Why he can't make it, or an empty text. From far away we don't know yet what will be in reach over there,
// so then it is only about his skill. The server finds out the rest before he walks.
std::string recipeProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, const Recipe& recipe, bool isFar);
