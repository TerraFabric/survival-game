#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Something that a player gets better at by doing it, such as carpentry. Never changes while the game runs.
struct SkillType
{
    std::string id;    // in files
    std::string name;  // for the players
    std::string icon;  // in notebook.json
    int startLevel = 0; // of someone new. Skills of the body, such as strength, start in the middle: normalLevel in Skills.h
};

// Data of the scene, on both sides: all skills from assets/data/skills.json. Works like ItemTypes.
class SkillTypes
{
public:
    explicit SkillTypes(const std::string& path); // throws a std::runtime_error that says what is wrong in the file

    std::uint16_t GetNumber(const std::string& id) const; // throws if there is no such skill
    const SkillType& Get(std::uint16_t number) const { return m_Types.at(number); }
    const std::vector<SkillType>& GetAll() const { return m_Types; }

    const std::string& GetHash() const { return m_Hash; } // see ReadDataFile

private:
    std::vector<SkillType> m_Types;
    std::string m_Hash;
};
