#pragma once

#include "items/Item.h"

#include <vox/scene/Scene.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

class ServerWorld;
struct StorageType;

// Containers in the world: furniture such as a crate, and a backpack that lies on the ground.
//
//     SERVER, StorageServer.cpp                    CLIENT, StorageClient.cpp
//     SendContainers: for each player, what is
//       in the containers in his reach, and
//       again when it changes.
//       ContainerMessage, only to him  ------->    ReceiveContainer: fills the copy of the container
//
// So a game doesn't know what is in a container that its player can't reach.

// Component, on both sides: furniture. Most of it holds items
struct Storage
{
    static constexpr const char* name = "Storage";
    std::uint16_t type = 0; // see StorageTypes::Get
    std::optional<Container> container; // None if its type holds nothing, such as a well. Also in a game that doesn't know yet what is inside
    void Fields(auto& fields) { fields(type); }
};

// From the server to one player
struct ContainerMessage
{
    static constexpr const char* name = "ContainerMessage";
    vox::NetworkId id = 0;
    Container container;
    void Fields(auto& fields) { fields(id, container); }
};

inline constexpr float storageReach = 2.0f; // in units. More than itemReach, because he can't stand on furniture

const StorageType& GetStorageType(vox::Scene& scene, vox::Entity storage); // for an entity with a Storage

// A piece of furniture, or something that lies on the ground
vox::Entity FindThing(vox::Scene& scene, vox::NetworkId id); // not valid if it is gone
float GetReachOf(vox::Entity thing);                         // how far a player can be from it

// Nobody reaches anything if he isn't valid
bool IsInReach(vox::Entity player, vox::Entity thing);

// The container of furniture, or of a backpack on the ground. nullptr if it has none, or if it is gone or too far away.
// In a game also if the server hasn't told us yet what is inside
Container* FindContainerInReach(vox::Scene& scene, vox::Entity player, vox::NetworkId id);

// All furniture and bags around him that hold something, in the same order on both sides: first furniture, then backpacks, then clothes with pockets
std::vector<vox::Entity> FindContainersInReach(vox::Scene& scene, vox::Entity player);

bool IsStationInReach(vox::Scene& scene, vox::Entity player, const std::string& name);

void AddCollider(vox::Entity storage, const StorageType& type); // on both sides, or he would walk through it in his own game

// Both need StorageTypes in the scene.
void AddStorageToServer(ServerWorld& world);
void AddStorageToClient(vox::Scene& scene, vox::Assets& assets); // the scene also needs a vox::Client
