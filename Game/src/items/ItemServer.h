#pragma once

#include "items/Item.h"
#include "task/Task.h"

// What the tasks do with items when their time is over. They check everything again, because the game of the player can lie.
// Only with Done and Partly something has changed.
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const GrabTask& task);
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const TakeTask& task);
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const WearTask& task);
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const WearOwnTask& task);
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const DropTask& task);
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const StowTask& task);
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const EquipTask& task);
