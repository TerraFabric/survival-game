#pragma once

#include "needs/Meal.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// What all storages of one type have in common, such as all crates. Never changes while the game runs.
struct StorageType
{
    std::string id;      // in files
    std::string name;    // for the players
    std::string icon;    // in notebook.json
    std::string mesh;    // path in assets
    glm::vec3 size{1};   // how much room it takes: nobody walks through it. The server doesn't load the mesh, so it can't see it there
    float holds = 0;     // kg that fit inside. 0: it is no container, such as a well
    float weight = 0;    // kg, while it is empty. 0: nobody can carry it away, such as a well
    float liftSeconds = 0; // until he has picked it up
    std::optional<Meal> drink; // he can drink here, as often as he wants
    std::string station; // recipes can ask for this one, see Recipe::station. Empty: nothing is made here
};

// Data of the scene, on both sides: all types from assets/data/storages.json. Works like ItemTypes.
class StorageTypes
{
public:
    StorageTypes(const std::string& path, const NeedTypes& needs); // throws a std::runtime_error that says what is wrong in the file

    std::uint16_t GetNumber(const std::string& id) const; // throws if there is no such type
    const StorageType& Get(std::uint16_t number) const { return m_Types.at(number); }
    const std::vector<StorageType>& GetAll() const { return m_Types; }
    const StorageType* FindStation(const std::string& station) const; // the first type for it. nullptr if there is none

    const std::string& GetHash() const { return m_Hash; } // see ReadDataFile

private:
    std::vector<StorageType> m_Types;
    std::string m_Hash;
};
