#pragma once

#include "building/Door.h"

#include <vector>

// What other Client.cpp files need of the doors. A door is always given as the wall that it is in

vox::Entity FindPointedDoor(vox::Scene& scene); // under the mouse. Not valid if something is in front of it
vox::Entity FindClosedDoorOnWay(vox::Scene& scene, glm::vec3 position, const std::vector<glm::vec3>& corners); // the first one that he will soon walk into

bool AskForDoor(vox::Scene& scene, vox::Entity wall, bool isOpen); // the server opens or closes it. false if that can't be, and our player reads why
void UseDoors(vox::Scene& scene, float seconds); // system: a click on a door, or the key for the nearest one. After the papers and before the menu, which closes with a click
