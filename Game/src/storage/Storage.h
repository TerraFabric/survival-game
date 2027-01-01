#pragma once

#include "items/Item.h"

#include <vox/scene/Scene.h>

#include <glm/glm.hpp>
#include <optional>
#include <string>
#include <vector>

class ServerWorld;

// Containers in the world: furniture such as a crate, and a backpack that lies on the ground. Who looks into one:
//
//     CLIENT, StorageClient.cpp                    SERVER, StorageServer.cpp
//     LookInto: he chose one
//       LookIntoMessage                ------->    ReceiveLookInto: remembers it in LooksInto
//     fills the copy of the container  <-------    SendContainers: if he is near, and when it changes,
//                                                    a ContainerMessage, only to him
//
// So a game doesn't know what is in a container that its player hasn't opened.

enum class StorageType
{
    Crate,
    Wardrobe,
    Workbench,
    Count
};

// What all storages of one type have in common
struct StorageInfo
{
    std::string name;    // for the players
    std::string icon;    // in notebook.json
    float maxWeight = 0; // in kg
    glm::vec3 size{1};
    glm::vec3 color{1};
    std::string station = {}; // recipes can ask for this one, see Recipe::station. Empty: nothing is made here
};

const StorageInfo& GetInfo(StorageType type);
bool IsStation(const std::string& name); // is there a type for it?

// Component, on both sides: furniture that holds items
struct Storage
{
    static constexpr const char* name = "Storage";
    StorageType type = StorageType::Crate;
    Container container; // in a game only right for the one that its player looks into
    void Fields(auto& fields) { fields(type); }
};

// From the game to the server: show me what is in this one. 0: in none
struct LookIntoMessage
{
    static constexpr const char* name = "LookIntoMessage";
    vox::NetworkId id = 0;
    void Fields(auto& fields) { fields(id); }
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

// A piece of furniture, or something that lies on the ground
vox::Entity FindThing(vox::Scene& scene, vox::NetworkId id); // not valid if it is gone
float GetReachOf(vox::Entity thing);                         // how far a player can be from it

// Nobody reaches anything if he isn't valid
bool IsInReach(vox::Entity player, vox::Entity thing);

// The container of furniture, or of a backpack on the ground. nullptr if it has none, or if it is gone or too far away
Container* FindContainerInReach(vox::Scene& scene, vox::Entity player, vox::NetworkId id);

bool IsStationInReach(vox::Scene& scene, vox::Entity player, const std::string& name);

void AddCollider(vox::Entity storage); // on both sides, or he would walk through it in his own game

void AddStorageToServer(ServerWorld& world);
void AddStorageToClient(vox::Scene& scene); // the scene needs a vox::Client
