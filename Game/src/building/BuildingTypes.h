#pragma once

#include "crafting/Recipes.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <string>
#include <vector>

// How its mesh is made, see BuildingMeshClient.cpp
enum class BuildingShape
{
    Wall,
    Fence,
    Window, // this and the next go into a wall, see IsOpening
    Door
};

// What all buildings of one type have in common, such as all wooden walls. Never changes while the game runs.
struct BuildingType
{
    std::string id;                 // in files
    std::string name;               // for the players
    std::string icon;               // in notebook.json
    BuildingShape shape = BuildingShape::Wall;
    glm::vec3 size{1};              // how long, high and thick. On a diagonal it is longer, and in a gap shorter, see BuildPlace::length. Of a window or a door only the opening
    float sill = 0;                 // only for an opening: from the ground to its lower edge
    std::vector<RecipePart> needs;  // the materials
    float comesBack = 0;            // the part of them that is left when someone takes it apart, from 0 to 1. See GetReturned
    std::vector<std::string> tools; // he needs something with each of these uses with him, see ItemType::uses. Empty: no tools
    std::uint16_t skill = 0;        // as in a Recipe, and the same for the next three
    int level = 0;
    float experience = 0;
    float seconds = 0;
};

// It is placed on a built wall and makes an opening in it, so it has no place of its own
inline bool IsOpening(const BuildingType& type)
{
    return type.shape == BuildingShape::Window || type.shape == BuildingShape::Door;
}

// Data of the scene, on both sides: all types from assets/data/buildings.json. Works like ItemTypes.
class BuildingTypes
{
public:
    BuildingTypes(const std::string& path, const ItemTypes& items, const SkillTypes& skills); // throws a std::runtime_error that says what is wrong in the file

    // A type travels as its place in the list, as the number of an item type does.
    const std::vector<BuildingType>& GetAll() const { return m_Types; }
    const BuildingType* Find(std::uint16_t number) const { return number < m_Types.size() ? &m_Types[number] : nullptr; }
    std::uint16_t GetNumber(const std::string& id) const; // throws if there is none
    const std::string& GetHash() const { return m_Hash; } // see ReadDataFile

private:
    std::vector<BuildingType> m_Types;
    std::string m_Hash;
};
