#pragma once

#include "items/ItemPlaces.h"

#include <nlohmann/json_fwd.hpp>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

class SkillTypes;
class StorageTypes;
struct Skills;

// Making items out of other items. Both sides know all recipes: the game shows what is possible, and the server decides.

// So many of one type
struct RecipePart
{
    std::uint16_t type = 0; // see ItemTypes::Get
    int count = 1;
};

std::vector<RecipePart> ReadParts(const nlohmann::json& json, const ItemTypes& types); // such as { "stick": 1, "rope": 2 }. Throws if something is wrong

struct Recipe
{
    std::string id;                // in files
    std::string name;              // for the players, such as "planks"
    std::string order;             // in the menu, such as "Make planks" or "Fill the bottle"
    std::string doing;             // above him meanwhile, such as "Crafting" or "Filling"
    std::vector<RecipePart> needs; // used up
    std::string tool;              // he needs something with this use, see ItemType::uses. It isn't used up. Empty: no tool
    std::string station;           // furniture that he has to be near, see StorageType::station. Empty: he makes it by hand
    std::optional<std::uint16_t> skill; // his level in it makes him faster, and it grows with this. See SkillTypes::Get
    int level = 0;                 // he needs at least this level in the skill
    float experience = 0;          // what he gets for it
    float seconds = 0;             // at level 0, see GetWorkTime
    std::vector<RecipePart> makes;
};

// All recipes from assets/data/recipes.json. Never changes while the game runs.
class Recipes
{
public:
    Recipes(const std::string& path, const ItemTypes& items, const StorageTypes& storages, const SkillTypes& skills); // throws a std::runtime_error that says what is wrong in the file

    // A recipe travels as its place in the list, as the number of an item type does.
    const std::vector<Recipe>& GetAll() const { return m_Recipes; }
    const Recipe* Find(std::uint16_t number) const { return number < m_Recipes.size() ? &m_Recipes[number] : nullptr; }
    const std::string& GetHash() const { return m_Hash; } // the same as ItemTypes::GetHash

private:
    std::vector<Recipe> m_Recipes;
    std::string m_Hash;
};

bool HasUse(const ItemType& type, const std::string& use);

// What he can use: what he has, what is in the furniture and bags around him, and what lies there.
std::vector<const Item*> FindUsableItems(const Reach& reach);
int Count(const std::vector<const Item*>& usable, std::uint16_t type); // how many of this type are in all of them

// What he still needs. Nothing: he can make it
struct MissingParts
{
    std::vector<RecipePart> needs; // how many more of each
    std::vector<int> has;          // not missing: how many there are of each of Recipe::needs, in the same order
    bool tool = false;
    bool station = false;
    bool level = false; // his skill is too low

    bool IsEmpty() const { return needs.empty() && !tool && !station && !level; }
};

bool IsAtStation(const Reach& reach, const Recipe& recipe); // also if it needs none
MissingParts FindMissing(const ItemTypes& types, const Recipe& recipe, const std::vector<const Item*>& usable, const Skills& skills, bool atStation);
