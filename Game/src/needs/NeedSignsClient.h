#pragma once

#include <vox/scene/Scene.h>

#include <vector>

// Small papers at the lower right edge: what our player needs, such as food. The worse it is, the redder is the paper.

// Data of the scene
struct NeedSigns
{
    std::vector<int> levels;    // from the server, see MoodsMessage. Empty until then
    std::vector<float> shaking; // of each sign: for how many more seconds
    bool pointed = false;       // the mouse is on one of them, so it isn't on the world
};

void AddNeedSigns(vox::Scene& scene); // before the items, they draw all papers. The scene needs a vox::Client
