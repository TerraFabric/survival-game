#pragma once

#include "building/BuildingTypes.h"
#include "crafting/Recipes.h"
#include "items/ItemTypes.h"
#include "needs/NeedTypes.h"
#include "skills/SkillTypes.h"
#include "storage/StorageTypes.h"

#include <string>

// What the game and the server have to agree on.
inline constexpr const char* gameVersion = "0.30"; // change it when the messages change, so old games can't join
inline constexpr int gamePort = 7777;
inline constexpr float tickSeconds = 1.0f / 20; // a tick: the server updates the world this often

// What is in the files of assets/data
struct GameData
{
    explicit GameData(const std::string& folder) // throws if something is wrong in a file
        : needTypes(folder + "/needs.json"), itemTypes(folder + "/items.json", needTypes), storageTypes(folder + "/storages.json", needTypes), skillTypes(folder + "/skills.json"),
          recipes(folder + "/recipes.json", itemTypes, storageTypes, skillTypes), buildingTypes(folder + "/buildings.json", itemTypes, skillTypes)
    {
    }

    NeedTypes needTypes; // the first, because food and water name them
    ItemTypes itemTypes;
    StorageTypes storageTypes;
    SkillTypes skillTypes;
    Recipes recipes; // after the others, because they name them
    BuildingTypes buildingTypes;
};

// The numbers of item types, storage types, skills, needs, recipes and buildings travel, so both sides also need the same files.
inline std::string GetFullVersion(const GameData& data)
{
    return std::string(gameVersion) + "-" + data.itemTypes.GetHash() + "-" + data.storageTypes.GetHash() + "-" + data.skillTypes.GetHash() + "-" + data.needTypes.GetHash() + "-" + data.recipes.GetHash() + "-" + data.buildingTypes.GetHash();
}
