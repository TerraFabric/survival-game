#pragma once

#include "storage/Storage.h"
#include "task/Task.h"

#include <vox/network/Handshake.h>

#include <glm/glm.hpp>

// Players carry furniture from one house to another. It never becomes an item: it stays the same entity, with everything that is in it.
//
//     CLIENT                                       SERVER, CarryServer.cpp
//     the menu of furniture
//       PickUpTask                     ------->    FinishTask: now it has a CarriedBy
//     ShowCarried, CarryClient.cpp:    <-------      the replication of the engine
//       it moves with him, and blocks nobody       MoveCarried: here too
//     a preview, BuildModeClient.cpp, and a click
//       PutDownTask                    ------->    FinishTask: may it stand there? Then the CarriedBy is gone
//
// Equipment::furnitureWeight tells the player how heavy it is. His hands are full then.

// Component of a Storage, on both sides, while someone carries it
struct CarriedBy
{
    static constexpr const char* name = "CarriedBy";
    vox::ClientId player = 0;
    void Fields(auto& fields) { fields(player); }
};

vox::Entity FindCarried(vox::Scene& scene, vox::ClientId player); // what he carries. Not valid if it is nothing
vox::Transform GetCarriedPlace(vox::Scene& scene, vox::Entity furniture, const vox::Transform& player); // in front of him
float GetFurnitureWeight(vox::Scene& scene, vox::Entity furniture); // in kg, with everything inside. Only the server always knows that

// Why it can't stand there, for the player. nullptr if it can. The game asks in every frame, and the server at the end of the task
const char* FindPutDownProblem(vox::Scene& scene, vox::Entity player, std::uint16_t type, glm::vec2 position, float angle);

// On the server, when their time is over
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const PickUpTask& task);
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const PutDownTask& task);

void OrderPickUp(vox::Scene& scene, vox::Entity furniture); // in the game: he walks there, and his hands get free first
void OrderPutDown(vox::Scene& scene, glm::vec2 position, float angle);

void AddCarryToServer(ServerWorld& world);
void AddCarryToClient(vox::Scene& scene); // after the players, so it is where they are in this frame
