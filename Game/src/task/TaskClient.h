#pragma once

#include "task/Task.h"

#include <vox/scene/Scene.h>

// What other Client.cpp files need to give our player something to do

void ReplaceTasks(vox::Scene& scene, std::deque<Task> tasks); // he drops what he was doing

// System: does the first task. It runs after ReadPlayerIntent, because a key stops everything
// and before SendInput, because it changes where he walks
void UpdateTasks(vox::Scene& scene, float seconds);

bool IsTaskRunning(vox::Scene& scene);    // does the server do one for our player now? Not while he walks
inline constexpr int progressHeight = 30; // this much of the screen above his head is used then, in pixels of the ui
