#include "building/BuildingTypes.h"

#include "building/Building.h"
#include "data/DataFile.h"
#include "items/ItemTypes.h"
#include "skills/SkillTypes.h"
#include "skills/Skills.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <stdexcept>

static BuildingShape ReadShape(const std::string& name)
{
    if (name == "wall") return BuildingShape::Wall;
    if (name == "fence") return BuildingShape::Fence;
    if (name == "window") return BuildingShape::Window;
    if (name == "door") return BuildingShape::Door;
    throw std::runtime_error("there is no shape \"" + name + "\"");
}

static BuildingType ReadBuildingType(const std::string& id, const nlohmann::json& json, const ItemTypes& items, const SkillTypes& skills)
{
    BuildingType type;
    type.id = id;
    type.name = json.at("name").get<std::string>(); // "at" throws if it isn't there
    type.icon = json.at("icon").get<std::string>();
    type.shape = ReadShape(json.at("shape").get<std::string>());
    const auto size = json.at("size").get<std::array<float, 3>>();
    type.size = {size[0], size[1], size[2]};
    type.sill = json.value("sill", 0.0f);
    type.needs = ReadParts(json.at("needs"), items);
    type.comesBack = json.at("comesBack").get<float>();
    type.tools = json.value("tools", std::vector<std::string>());
    type.skill = skills.GetNumber(json.at("skill").get<std::string>()); // throws if there is no such skill
    type.level = json.value("level", 0);
    type.experience = json.value("experience", 0.0f);
    type.seconds = json.at("seconds").get<float>();

    if (json.at("size").size() != 3 || type.size.x < shortestWall || type.size.y <= 0 || type.size.z <= 0) throw std::runtime_error("the size has to be 3 numbers, all more than 0, and the first one at least " + std::to_string(shortestWall));
    if (type.comesBack < 0 || type.comesBack > 1) throw std::runtime_error("what comes back has to be from 0 to 1");
    if (type.seconds <= 0) throw std::runtime_error("the seconds have to be more than 0");
    if (type.level < 0 || type.level > maxLevel) throw std::runtime_error("the level has to be from 0 to " + std::to_string(maxLevel));
    for (const std::string& tool : type.tools)
        if (std::none_of(items.GetAll().begin(), items.GetAll().end(), [&](const ItemType& item) { return HasUse(item, tool); })) // or a typo would make it impossible
            throw std::runtime_error("no item has the use \"" + tool + "\"");
    return type;
}

BuildingTypes::BuildingTypes(const std::string& path, const ItemTypes& items, const SkillTypes& skills)
{
    m_Hash = ReadDataFile(path, [&](const std::string& id, const nlohmann::json& json) { m_Types.push_back(ReadBuildingType(id, json, items, skills)); });
}

std::uint16_t BuildingTypes::GetNumber(const std::string& id) const
{
    for (std::size_t i = 0; i < m_Types.size(); ++i)
        if (m_Types[i].id == id) return static_cast<std::uint16_t>(i);
    throw std::runtime_error("There is no building \"" + id + "\"");
}
