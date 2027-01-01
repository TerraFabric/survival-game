#pragma once

#include "crafting/Recipes.h"
#include "items/ItemClient.h"

// For the menu of a material or a station: what our player can make there

// What the menu is about: one of these two
struct CraftTarget
{
    ItemRef material;
    vox::Entity station;
};

bool IsMaterial(const Recipe& recipe, const Item& item);

// Why he can't make it now, such as "needs Rope, Stone". Empty if he can
std::string FindCraftProblem(vox::Scene& scene, const Recipe& recipe, const CraftTarget& target);

// He walks there if it is too far away, takes the tool into his hands, and makes it. recipe: its place in Recipes
void OrderCraft(vox::Scene& scene, std::uint16_t recipe, const CraftTarget& target);
