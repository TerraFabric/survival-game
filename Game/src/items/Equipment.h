#pragma once

#include "items/Item.h"
#include "items/ItemTypes.h"

#include <optional>

// What is on the body of a player. On the server a component of each player, in the game data of the scene: only our own.
// To store something he needs a container in one of them, such as the pockets of his trousers.
struct Equipment
{
    std::optional<Item> hands;                      // a tool that he uses, or something bulky that he carries
    std::optional<Item> worn[int(WearSlot::Count)]; // in the order of WearSlot
    float maxWeightInHands = 0;                     // kg of something bulky. The server sets it from his strength and his moods. One piece is always possible
    float furnitureWeight = 0;                      // kg of the furniture that he carries, see Carry.h. 0: none

    void Fields(auto& fields)
    {
        fields(hands, maxWeightInHands, furnitureWeight);
        for (std::optional<Item>& item : worn) fields(item);
    }
};

// From the server to one player, when it changes: what he has. Nobody else gets to know what is in his pockets.
struct EquipmentMessage
{
    static constexpr const char* name = "EquipmentMessage";
    Equipment equipment;
    void Fields(auto& fields) { fields(equipment); }
};

// Component, on both sides: what everyone can see in the hands of a player.
struct HeldItem
{
    static constexpr const char* name = "HeldItem";
    std::optional<Item> item;
    void Fields(auto& fields) { fields(item); }
};

// Where Grab puts something.
enum class GrabPlace
{
    Nowhere, // there is no room
    Hands,
    Container // of something that he wears
};

struct GrabTarget
{
    GrabPlace place = GrabPlace::Nowhere;
    int count = 0;                  // how many of the pile go there
    WearSlot slot = WearSlot::Back; // only for Container: whose
};

bool HasFreeHands(const Equipment& equipment); // no item and no furniture

// How much of mostWeight is in his hands: 0.5 is half. It can be more than 1, one heavy piece is always possible. A tool is no load
float GetLoad(const ItemTypes& types, const Equipment& equipment, float mostWeight);

Equipment CreateStartEquipment(const ItemTypes& types); // what everyone has at the start

// The first asks, and changes nothing. The second does it, until the pile is empty or nothing has room
// It returns how many he took, the pile keeps the rest
GrabTarget FindGrabTarget(const ItemTypes& types, const Equipment& equipment, const Item& pile);
int GrabFrom(const ItemTypes& types, Equipment& equipment, Item& pile);

// Where the tool from his hands goes: the first container with room. None if there is no room, or he holds no tool
std::optional<WearSlot> FindStowSlot(const ItemTypes& types, const Equipment& equipment);

// Can he only take it if he stows his tool first? So for something bulky, when his hands aren't free
bool NeedsStow(const ItemTypes& types, const Equipment& equipment, const Item& pile);

// Only for a type with a WearSlot. Returns what he wore there before, with everything that is inside
std::optional<Item> Wear(const ItemTypes& types, Equipment& equipment, Item item);
