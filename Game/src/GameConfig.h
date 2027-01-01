#pragma once

#include "crafting/Recipes.h"
#include "items/ItemTypes.h"

#include <string>

// What the game and the server have to agree on.
inline constexpr const char* gameVersion = "0.16"; // change it when the messages change, so old games can't join
inline constexpr int gamePort = 7777;
inline constexpr float tickSeconds = 1.0f / 20; // a tick: the server updates the world this often

// What is in the files of assets/data
struct GameData
{
    explicit GameData(const std::string& folder) : itemTypes(folder + "/items.json"), recipes(folder + "/recipes.json", itemTypes) {} // throws if something is wrong in a file

    ItemTypes itemTypes;
    Recipes recipes;
};

// The numbers of item types and recipes travel, so both sides also need the same files.
inline std::string GetFullVersion(const GameData& data)
{
    return std::string(gameVersion) + "-" + data.itemTypes.GetHash() + "-" + data.recipes.GetHash();
}
