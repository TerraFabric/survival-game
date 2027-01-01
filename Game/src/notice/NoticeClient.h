#pragma once

#include <vox/scene/Scene.h>

#include <string>

// A short text above our player, such as "No room". Only we see it.

void AddNotices(vox::Scene& scene);
void ShowNotice(vox::Scene& scene, const std::string& text); // instead of the one before. An empty text changes nothing