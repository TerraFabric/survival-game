#pragma once

#include "task/Task.h"

// Uses up the materials and makes a Building out of the blueprint, if nothing is missing. Until then nothing is used up
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const BuildTask& task);

// The window or the door in it is gone, or the building itself, and some of the materials lie there
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const TakeApartTask& task);