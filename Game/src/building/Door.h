#pragma once

#include <vox/network/Replication.h>
#include <vox/scene/Scene.h>

#include <glm/glm.hpp>

class ServerWorld;

// A door is no entity of its own: the Building of its wall knows that there is one, and if it is open.
//
//     CLIENT, DoorClient.cpp                       SERVER, DoorServer.cpp
//     UseDoors: a click on it, or the key
//     TaskClient.cpp: one is in the way
//       while he walks somewhere by himself
//       SetDoorMessage                 ------->    SetDoor: is he near, is nobody in it?
//     PrepareBuildings: the way is free, <-----      Building::isOpen, and the replication
//       or not                                       of the engine
//     ShowDoors: the door turns

inline constexpr float doorReach = 2; // in units, how far from its middle a player can be to open and close it

// Component, on both sides: stands in a closed door, as a child of the wall, and blocks the way with its Collider. It is gone while the door is open
struct ClosedDoor
{
};

// From the game to the server. It says what the door should be and not "the other way", so two players who open it at once don't close it again
struct SetDoorMessage
{
    static constexpr const char* name = "SetDoorMessage";
    vox::NetworkId wall = 0;
    bool isOpen = false;
    void Fields(auto& fields) { fields(wall, isOpen); }
};

bool HasDoor(vox::Scene& scene, vox::Entity wall); // it may be anything, or not valid
vox::Entity FindClosedDoor(vox::Entity wall);      // its ClosedDoor. Not valid if it is open
bool IsInDoorway(vox::Scene& scene, vox::Entity wall, glm::vec3 position); // would a player who stands there touch the closed door?
bool IsDoorwayFree(vox::Scene& scene, vox::Entity wall); // is no player in it? Only then it can close

void AddDoorsToServer(ServerWorld& world);
void AddDoorsToClient(vox::Scene& scene); // after the systems of the buildings
