#include "storage/StorageTypes.h"

#include "data/DataFile.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <stdexcept>

static StorageType ReadStorageType(const std::string& id, const nlohmann::json& json, const NeedTypes& needs)
{
    StorageType type;
    type.id = id;
    type.name = json.at("name").get<std::string>(); // "at" throws if it isn't there
    type.icon = json.at("icon").get<std::string>();
    type.mesh = json.at("mesh").get<std::string>();
    const auto size = json.at("size").get<std::array<float, 3>>();
    type.size = {size[0], size[1], size[2]};
    type.holds = json.value("holds", 0.0f); // "value" takes the second one if it isn't there
    type.weight = json.value("weight", 0.0f);
    type.liftSeconds = json.value("liftSeconds", 0.0f);
    if (json.contains("drink")) type.drink = ReadMeal(json.at("drink"), true, needs);
    type.station = json.value("station", "");

    if (json.at("size").size() != 3 || type.size.x <= 0 || type.size.y <= 0 || type.size.z <= 0) throw std::runtime_error("the size has to be 3 numbers, all more than 0");
    if (type.holds < 0 || (type.holds == 0 && type.station.empty())) throw std::runtime_error("it has to hold more than 0, or be a station");
    if (type.weight < 0 || (type.weight > 0 && type.liftSeconds <= 0)) throw std::runtime_error("what has a weight needs liftSeconds too, both more than 0");
    return type;
}

StorageTypes::StorageTypes(const std::string& path, const NeedTypes& needs)
{
    m_Hash = ReadDataFile(path, [&](const std::string& id, const nlohmann::json& json) { m_Types.push_back(ReadStorageType(id, json, needs)); });
}

std::uint16_t StorageTypes::GetNumber(const std::string& id) const
{
    for (std::size_t i = 0; i < m_Types.size(); ++i)
        if (m_Types[i].id == id) return static_cast<std::uint16_t>(i);
    throw std::runtime_error("There is no storage \"" + id + "\" in storages.json");
}

const StorageType* StorageTypes::FindStation(const std::string& station) const
{
    if (station.empty()) return nullptr; // most furniture has none
    const auto found = std::find_if(m_Types.begin(), m_Types.end(), [&](const StorageType& type) { return type.station == station; });
    return found != m_Types.end() ? &*found : nullptr;
}
