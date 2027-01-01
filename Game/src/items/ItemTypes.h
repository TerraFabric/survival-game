#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <optional>

// Where on the body something is worn. Grab looks for room in this order, so the backpack comes first.
enum class WearSlot
{
    Back,
    Legs,
    Feet,
    Head,
    Torso,
    Count
};

// What all items of one type have in common, such as all axes. Never changes while the game runs.
struct ItemType
{
    std::string id;                 // in files
    std::string name;               // for the players
    std::string mesh;               // path in assets

    float weight = 0;               // of one, in kg
    float holds = 0;                // kg that fit inside, such as in a backpack.
    bool equippable = false;        // a tool that he can use in his hand
    bool isBulky = false;           // too large for any container, only the hands can carry it

    std::optional<WearSlot> wear;   // for clothes and backpacks
    std::vector<std::string> uses;  // what it is good for as a tool, such as "cutting wood". A recipe asks for the use, so any axe is fine
};

std::string CreateHash(const std::string& text); // short, and the same on every computer

// Data of the scene, on both sides: all types from assets/data/items.json.
class ItemTypes
{
public:
    explicit ItemTypes(const std::string& path); // throws a std::runtime_error that says what is wrong in the file

    // The number of a type is its place in the list. It changes when the file changes, so only ids belong in files.
    std::uint16_t GetNumber(const std::string& id) const; // throws if there is no such type
    const ItemType& Get(std::uint16_t number) const { return m_Types.at(number); }
    const std::vector<ItemType>& GetAll() const { return m_Types; }

    const std::string& GetHash() const { return m_Hash; } // short text that is different when anything in the file is different

private:
    std::vector<ItemType> m_Types;
    std::string m_Hash;
};
