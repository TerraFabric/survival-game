#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <optional>

class NeedTypes;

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

// One need gets better by this much. Less than 0 makes it worse, such as chips, which make him thirsty
struct NeedRelief
{
    std::uint16_t need = 0; // its place in NeedTypes
    float amount = 0;
};

// What happens when he eats or drinks one of it
struct Meal
{
    bool isDrink = false;
    float seconds = 0;
    std::vector<NeedRelief> lowers;
    std::string leaves; // the id of an item that he keeps, such as an empty bottle. Empty: nothing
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
    std::optional<Meal> meal;       // for food and drinks
    std::vector<std::string> uses;  // what it is good for as a tool, such as "cutting wood". A recipe asks for the use, so any axe is fine
};

// Data of the scene, on both sides: all types from assets/data/items.json.
class ItemTypes
{
public:
    ItemTypes(const std::string& path, const NeedTypes& needs); // throws a std::runtime_error that says what is wrong in the file

    // The number of a type is its place in the list. It changes when the file changes, so only ids belong in files.
    std::uint16_t GetNumber(const std::string& id) const; // throws if there is no such type
    const ItemType& Get(std::uint16_t number) const { return m_Types.at(number); }
    const std::vector<ItemType>& GetAll() const { return m_Types; }

    const std::string& GetHash() const { return m_Hash; } // see ReadDataFile

private:
    std::vector<ItemType> m_Types;
    std::string m_Hash;
};
