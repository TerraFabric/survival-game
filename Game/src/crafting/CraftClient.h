#pragma once

#include "crafting/Recipes.h"
#include "items/ItemClient.h"

// For the menu of a material or a station, and for the RecipeBook: what our player can make

// Where he has to go for it: to one of these two. Without both he makes it where he stands
struct CraftTarget
{
    ItemRef material;
    vox::Entity station;
};

bool IsMaterial(const Recipe& recipe, const Item& item);

MissingParts FindMissingParts(vox::Scene& scene, const Recipe& recipe, const CraftTarget& target);

// Such as "Carpentry 1". Only for a recipe with a skill
std::string GetNeededLevel(vox::Scene& scene, const Recipe& recipe);

// Why he can't make it now, such as "needs Rope, Stone". Empty if he can
std::string FindCraftProblem(vox::Scene& scene, const Recipe& recipe, const CraftTarget& target);

// He walks there if it is too far away, takes the tool into his hands, and makes it. recipe: its place in Recipes
void OrderCraft(vox::Scene& scene, std::uint16_t recipe, const CraftTarget& target);
