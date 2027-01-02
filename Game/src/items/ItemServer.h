#pragma once

#include "items/Item.h"
#include "task/Task.h"

void GiveTo(vox::Scene& scene, vox::Entity player, Item item);     // wherever he has room, and what doesn't fit goes to his feet
void DropAtFeet(vox::Scene& scene, vox::Entity player, Item item); // onto a pile of the same type, or next to what lies there
void DropAt(vox::Scene& scene, glm::vec3 place, Item item);        // the same around any place on the ground

// What the tasks do with items when their time is over. They check everything again, because the game of the player can lie.
// Only with Done and Partly something has changed.
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const GrabTask& task);
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const TakeTask& task);
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const WearTask& task);
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const WearOwnTask& task);
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const DropTask& task);
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const StowTask& task);
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const EquipTask& task);
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const EatTask& task);
