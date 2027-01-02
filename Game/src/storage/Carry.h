#pragma once

#include "storage/Storage.h"
#include "task/Task.h"

#include <vox/network/Handshake.h>

#include <vox/physics/Collision.h>

#include <glm/glm.hpp>

#include <optional>

struct Equipment;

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
// What is too heavy for that he can still push over the ground, in PushClient.cpp:
//     PushTask                         ------->    FinishTask: the CarriedBy has a Push
//     his inputs: PushFurniture in     ------->    the same PushFurniture, so both get to the same place
//       MovePlayer
//     TurnPushedMessage, LetGoMessage  ------->    TurnPushed, LetGo
//
// Equipment::furnitureWeight tells the player how heavy it is. His hands are full then.

// It stays on the ground and keeps its angle, and its place from him
struct Push
{
    glm::vec2 offset{0}; // from his middle to its middle, x and z in the world
    float angle = 0;     // around y, in radians
    void Fields(auto& fields) { fields(offset, angle); }
};

// Component of a Storage, on both sides, while someone carries or pushes it
struct CarriedBy
{
    static constexpr const char* name = "CarriedBy";
    vox::ClientId player = 0;
    std::optional<Push> push; // None: it is in his hands
    void Fields(auto& fields) { fields(player, push); }
};

// From the game to the server
struct LetGoMessage
{
    static constexpr const char* name = "LetGoMessage";
    void Fields(auto&) {}
};

// From the game to the server: by 45 degrees
struct TurnPushedMessage
{
    static constexpr const char* name = "TurnPushedMessage";
    void Fields(auto&) {}
};

vox::Entity FindCarried(vox::Scene& scene, vox::ClientId player); // what he carries or pushes. Not valid if it is nothing
bool IsPushed(vox::Entity furniture);
vox::Transform GetCarriedPlace(vox::Scene& scene, vox::Entity furniture, const vox::Transform& player); // in front of him, or where he pushes it
float GetFurnitureWeight(vox::Scene& scene, vox::Entity furniture); // in kg, with everything inside. Only the server always knows that

bool CanCarryFurniture(const Equipment& equipment, float weight);   // with all his strength. What is heavier he can only push

vox::Obstacle GetFurnitureBox(const StorageType& type, glm::vec2 position, float angle); // as it would stand there

// Where he gets to with what he pushes, instead of "to". Neither of them goes through anything, and along a wall they slide
glm::vec3 PushFurniture(vox::Scene& scene, vox::Entity furniture, glm::vec3 from, glm::vec3 to);
std::optional<Push> FindTurnedPush(vox::Scene& scene, vox::Entity furniture, glm::vec3 player); // None if there is no room to turn it

// Why it can't stand there, for the player. nullptr if it can. The game asks in every frame, and the server at the end of the task
const char* FindPutDownProblem(vox::Scene& scene, vox::Entity player, std::uint16_t type, glm::vec2 position, float angle);

// On the server, when their time is over
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const PickUpTask& task);
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const PutDownTask& task);
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const PushTask& task);

void OrderPickUp(vox::Scene& scene, vox::Entity furniture); // in the game: he walks there, and his hands get free first
void OrderPutDown(vox::Scene& scene, glm::vec2 position, float angle);
void OrderPush(vox::Scene& scene, vox::Entity furniture);   // the same as for picking up
vox::Entity FindOwnPushed(vox::Scene& scene);               // what our player pushes. Not valid if it is nothing
void LetGoOfPushed(vox::Scene& scene);                      // it stays where it is. Does nothing if he pushes nothing
void UpdatePushing(vox::Scene& scene, float seconds);       // system: the keys for it. Before the one that places things

void AddCarryToServer(ServerWorld& world);
void AddCarryToClient(vox::Scene& scene); // after the players, so it is where they are in this frame
