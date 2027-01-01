#pragma once

#include "items/ItemPlaces.h"

#include <cstdint>
#include <string>
#include <vector>

class StorageTypes;

// Making items out of other items. Both sides know all recipes: the game shows what is possible, and the server decides.

// So many of one type
struct RecipePart
{
    std::uint16_t type = 0; // see ItemTypes::Get
    int count = 1;
};

struct Recipe
{
    std::string id;                // in files
    std::string name;              // for the players, in a sentence such as "Make planks"
    std::vector<RecipePart> needs; // used up
    std::string tool;              // he needs something with this use, see ItemType::uses. It isn't used up. Empty: no tool
    std::string station;           // furniture that he has to be near, see StorageType::station. Empty: he makes it by hand
    float seconds = 0;
    std::vector<RecipePart> makes;
};

// All recipes from assets/data/recipes.json. Never changes while the game runs.
class Recipes
{
public:
    Recipes(const std::string& path, const ItemTypes& items, const StorageTypes& storages); // throws a std::runtime_error that says what is wrong in the file

    // A recipe travels as its place in the list, as the number of an item type does.
    const std::vector<Recipe>& GetAll() const { return m_Recipes; }
    const Recipe* Find(std::uint16_t number) const { return number < m_Recipes.size() ? &m_Recipes[number] : nullptr; }
    const std::string& GetHash() const { return m_Hash; } // the same as ItemTypes::GetHash

private:
    std::vector<Recipe> m_Recipes;
    std::string m_Hash;
};

bool HasUse(const ItemType& type, const std::string& use);

// What he can use: what he has, what lies around him, and what is in the container in the world that he looks into.
// Not what is in other furniture, because his game doesn't know it. openContainer: 0 for none
std::vector<const Item*> FindUsableItems(const Reach& reach, vox::NetworkId openContainer);

// What he still needs. Nothing: he can make it
struct MissingParts
{
    std::vector<RecipePart> needs; // how many more of each
    bool tool = false;
    bool station = false;

    bool IsEmpty() const { return needs.empty() && !tool && !station; }
};

bool IsAtStation(const Reach& reach, const Recipe& recipe); // also if it needs none
MissingParts FindMissing(const ItemTypes& types, const Recipe& recipe, const std::vector<const Item*>& usable, bool atStation);
