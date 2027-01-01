#include "items/ItemTypes.h"

#include <nlohmann/json.hpp>

#include <format>
#include <fstream>
#include <stdexcept>

static constexpr const char* wearSlotNames[int(WearSlot::Count)] = {"back", "legs", "feet", "head", "torso"}; // in the order of WearSlot

static WearSlot ReadWearSlot(const std::string& name)
{
    for (int i = 0; i < int(WearSlot::Count); ++i)
        if (name == wearSlotNames[i]) return static_cast<WearSlot>(i);
    throw std::runtime_error("nothing can be worn on \"" + name + "\"");
}

static ItemType ReadItemType(const std::string& id, const nlohmann::json& json)
{
    ItemType type;
    type.id = id;
    type.name = json.at("name").get<std::string>(); // "at" throws if it isn't there
    type.mesh = json.at("mesh").get<std::string>();

    type.weight = json.at("weight").get<float>();
    type.holds = json.value("holds", 0.0f); // "value" takes the second one if it isn't there
    type.equippable = json.value("equippable", false);
    type.isBulky = json.value("bulky", false);

    if (json.contains("wear")) type.wear = ReadWearSlot(json.at("wear").get<std::string>());

    type.uses = json.value("uses", std::vector<std::string>());

    if(type.weight <= 0) throw std::runtime_error("the weight has to be more than 0");
    return type;
}

// FNV-1a. Not std::hash, that one can be different on another system.
std::string CreateHash(const std::string& text)
{
    std::uint32_t hash = 2166136261u;
    for (unsigned char letter : text) hash = (hash ^ letter) * 16777619u;
    return std::format("{:08x}", hash);
}

ItemTypes::ItemTypes(const std::string& path)
{
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Can't open " + path);

    std::string id; // where we are, for the message
    try
    {
        const nlohmann::json json = nlohmann::json::parse(file);
        for (const auto& [key, value] : json.items()) // sorted by id, so the order in the file doesn't matter
        {
            id = key;
            m_Types.push_back(ReadItemType(id, value));
        }
        m_Hash = CreateHash(json.dump()); // without the spaces and line ends of the file
    }
    catch (const std::exception& error)
    {
        throw std::runtime_error(path + (id.empty() ? "" : ", \"" + id + "\"") + ": " + error.what());
    }
}

std::uint16_t ItemTypes::GetNumber(const std::string& id) const
{
    for (std::size_t i = 0; i < m_Types.size(); ++i)
        if (m_Types[i].id == id) return static_cast<std::uint16_t>(i);
    throw std::runtime_error("There is no item \"" + id + "\" in items.json");
}
