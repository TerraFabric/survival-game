#pragma once

#include "items/Equipment.h"

#include <vox/network/Replication.h>

#include <compare>
#include <cstdint>
#include <optional>

// Where an item is, for everything that a player can get at: his hands, what he wears, and the containers around him.
// These places travel, so the server has to look if something is there.

// One container: in something that he wears, or in the world
struct ContainerPlace
{
    WearSlot worn = WearSlot::Back; // only if world is 0
    vox::NetworkId world = 0;       // furniture, or a backpack on the ground. 0: he wears it

    auto operator<=>(const ContainerPlace&) const = default;
    void Fields(auto& fields) { fields(worn, world); }
};

// One item
struct ItemPlace
{
    std::optional<WearSlot> worn;       // in the container of what he wears here
    std::optional<std::uint16_t> index; // in the container. None: what he wears itself
    std::uint16_t type = 0;             // what we saw there. If it is something else by now, it is the wrong place
    vox::NetworkId world = 0;           // in the container of this one. Without this and worn it is in his hands

    bool IsInHands() const { return !worn && world == 0; }
    bool IsWorn() const { return worn && !index; }
    std::optional<ContainerPlace> GetContainer() const // what it is in. None for the hands, and for what he wears itself
    {
        if (world != 0) return ContainerPlace{.world = world};
        if (worn && index) return ContainerPlace{*worn};
        return {};
    }
    bool operator==(const ItemPlace&) const = default;
    void Fields(auto& fields) { fields(worn, index, type, world); }
};

// What the functions below look at
struct Reach
{
    vox::Scene& scene;
    vox::Entity player;
    Equipment& equipment; // on the server it belongs to the player, in the game to the scene
};

// nullptr if it isn't there, or too far away
Container* FindContainer(const Reach& reach, const ContainerPlace& place);
const Item* FindItem(const Reach& reach, const ItemPlace& place);

Item TakeOut(const Reach& reach, const ItemPlace& place, int count); // ask FindItem before, and not for more than there are

// For one container. The first asks how many of the pile fit, 0 also if there is no such container.
// The second puts them there, the pile keeps the rest. It returns how many it moved
int GetRoomIn(const Reach& reach, const ContainerPlace& place, const Item& pile);
int PutInto(const Reach& reach, const ContainerPlace& place, Item& pile);
