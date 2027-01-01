#pragma once

#include "task/Task.h"

// Uses up the materials and gives him what he made, if nothing is missing. Until then nothing is used up
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const CraftTask& task);
