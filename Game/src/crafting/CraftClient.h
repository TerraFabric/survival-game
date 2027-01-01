#pragma once

#include "crafting/Recipes.h"
#include "items/ItemClient.h"

// For the menu of an item: what our player can make with it

bool IsMaterial(const Recipe& recipe, const Item& item);

// Why he can't make it now, such as "needs Rope, Stone". Empty if he can
std::string FindCraftProblem(vox::Scene& scene, const Recipe& recipe, const ItemRef& material);

// He takes the tool into his hands, walks to the material if it is too far away, and makes it. recipe: its place in Recipes
void OrderCraft(vox::Scene& scene, std::uint16_t recipe, const ItemRef& material);
