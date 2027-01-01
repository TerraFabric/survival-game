#pragma once

#include "storage/Storage.h"

// What other Client.cpp files need to look into containers

// Data of the scene: which container our player sees now
struct OpenContainer
{
    vox::NetworkId id = 0; // 0: none
    bool known = false;    // or the server hasn't told us yet what is inside
};

// All containers in the world that he could look into, always in the same order
std::vector<vox::Entity> FindContainersInReach(vox::Scene& scene, vox::Entity player);

void LookInto(vox::Scene& scene, vox::NetworkId id); // call it again in every frame if you like, it only asks for a new one
