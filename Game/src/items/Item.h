#pragma once

#include <vox/scene/Scene.h>
#include <vox/network/Replication.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace vox
{
    class Assets;
}
class ServerWorld;
class ItemTypes;
struct Item;

// A place that holds items
struct Container
{
    float maxWeight = 0;
    std::vector<Item> items;
    void Fields(auto& fields) { fields(maxWeight, items); }
};

// One item, wherever it is. Not an entity, only data: it is in the list of a container, or in a GroundItem.
struct Item
{
    std::uint16_t type = 0;             // see ItemTypes::Get
    std::uint16_t count = 1;            // more for a pile
    std::optional<Container> container; // for a backpack, or trousers with pockets
    void Fields(auto& fields) { fields(type, count, container); }
};

Item CreateItem(const ItemTypes& types, const std::string& id, std::uint16_t count = 1); // with an empty container if it has one

// Component, on both sides: an item that lies in the world
struct GroundItem
{
    static constexpr const char* name = "GroundItem";
    Item item;
    void Fields(auto& fields) { fields(item.type, item.count); }
};

vox::Entity FindGroundItem(vox::Scene& scene, vox::NetworkId id); // not valid if it is gone

inline constexpr float itemReach = 1.5f; // in units, how far a player can be from an item to take it

// Both need ItemTypes in the scene.
void AddItemsToServer(ServerWorld& world);
void AddItemsToClient(vox::Scene& scene, vox::Assets& assets); // the scene also needs a vox::Client
