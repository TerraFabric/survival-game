#pragma once

#include "task/Task.h"
#include "crafting/Recipes.h"

// Both take as many as they can away, and return how many are still needed
int UseUp(Item& pile, const RecipePart& part, int needed);
int UseUp(const Reach& reach, const RecipePart& part); // from the same places as FindUsableItems, and in the same order

// Uses up the materials and gives him what he made, if nothing is missing. Until then nothing is used up
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const CraftTask& task);
