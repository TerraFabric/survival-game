#include "building/BuildingTypes.h"

#include "building/Building.h"
#include "data/DataFile.h"

#include <nlohmann/json.hpp>

#include <array>
#include <stdexcept>

static BuildingType ReadBuildingType(const std::string& id, const nlohmann::json& json, const ItemTypes& items)
{
    BuildingType type;
    type.id = id;
    type.name = json.at("name").get<std::string>(); // "at" throws if it isn't there
    type.icon = json.at("icon").get<std::string>();
    const auto size = json.at("size").get<std::array<float, 3>>();
    type.size = {size[0], size[1], size[2]};
    type.needs = ReadParts(json.at("needs"), items);

    if (json.at("size").size() != 3 || type.size.x < shortestWall || type.size.y <= 0 || type.size.z <= 0) throw std::runtime_error("the size has to be 3 numbers, all more than 0, and the first one at least " + std::to_string(shortestWall));
    return type;
}

BuildingTypes::BuildingTypes(const std::string& path, const ItemTypes& items)
{
    m_Hash = ReadDataFile(path, [&](const std::string& id, const nlohmann::json& json) { m_Types.push_back(ReadBuildingType(id, json, items)); });
}
