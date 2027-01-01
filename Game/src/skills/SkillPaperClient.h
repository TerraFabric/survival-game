#pragma once

#include <vox/scene/Scene.h>

// A paper with all skills of our player: his level in each, and how far the next one is.

// Data of the scene
struct SkillPaper
{
    bool open = false;
    bool pointed = false; // the mouse is on its button, so it isn't on the world
};

void AddSkillPaper(vox::Scene& scene); // before the items, they draw all papers
