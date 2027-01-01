#pragma once

#include "crafting/Recipes.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <string>
#include <vector>

// What all buildings of one type have in common, such as all wooden walls. Never changes while the game runs.
struct BuildingType
{
    std::string id;                 // in files
    std::string name;               // for the players
    std::string icon;               // in notebook.json
        glm::vec3 size{1};             // how long, high and thick. On a diagonal it is longer, and in a gap shorter, see BuildPlace::length
    std::vector<RecipePart> needs;  // the materials
    std::vector<std::string> tools; // he needs something with each of there uses with him, see ItemType::uses. Empty: no tools
    std::uint16_t skill = 0;        // as in a Recipe, and the same for the next three
    int level = 0;
    float experience = 0;
    float seconds = 0;
};

// Data of the scene, on both sides: all types from assets/data/buildings.json. Works like ItemTypes.
class BuildingTypes
{
public:
    BuildingTypes(const std::string& path, const ItemTypes& items, const SkillTypes& skills); // throws a std::runtime_error that says what is wrong in the file

    // A type travels as its place in the list, as the number of an item type does.
    const std::vector<BuildingType>& GetAll() const { return m_Types; }
    const BuildingType* Find(std::uint16_t number) const { return number < m_Types.size() ? &m_Types[number] : nullptr; }
    const std::string& GetHash() const { return m_Hash; } // see ReadDataFile

private:
    std::vector<BuildingType> m_Types;
    std::string m_Hash;
};
