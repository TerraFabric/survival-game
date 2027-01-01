#include "items/ItemTypes.h"

#include "data/DataFile.h"
#include "needs/NeedTypes.h"

#include <nlohmann/json.hpp>

#include <stdexcept>

static constexpr const char* wearSlotNames[int(WearSlot::Count)] = {"back", "legs", "feet", "head", "torso"}; // in the order of WearSlot

static WearSlot ReadWearSlot(const std::string& name)
{
    for (int i = 0; i < int(WearSlot::Count); ++i)
        if (name == wearSlotNames[i]) return static_cast<WearSlot>(i);
    throw std::runtime_error("nothing can be worn on \"" + name + "\"");
}

// Such as { "seconds": 4, "lowers": { "hunger": 15, "thirst": -10 } }
static Meal ReadMeal(const nlohmann::json& json, bool isDrink, const NeedTypes& needs)
{
    Meal meal{.isDrink = isDrink, .seconds = json.at("seconds").get<float>(), .leaves = json.value("leaves", "")};
    for (const auto& [need, amount] : json.at("lowers").items()) meal.lowers.push_back({needs.GetNumber(need), amount.get<float>()}); // throws if there is no such need
    if (meal.seconds <= 0) throw std::runtime_error("the seconds have to be more than 0");
    return meal;
}

static ItemType ReadItemType(const std::string& id, const nlohmann::json& json, const NeedTypes& needs)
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

    if (json.contains("eat")) type.meal = ReadMeal(json.at("eat"), false, needs);
    if (json.contains("drink")) type.meal = ReadMeal(json.at("drink"), true, needs);

    type.uses = json.value("uses", std::vector<std::string>());

    if(type.weight <= 0) throw std::runtime_error("the weight has to be more than 0");
    return type;
}

ItemTypes::ItemTypes(const std::string& path, const NeedTypes& needs)
{
    m_Hash = ReadDataFile(path, [&](const std::string& id, const nlohmann::json& json) { m_Types.push_back(ReadItemType(id, json, needs)); });
    for (const ItemType& type : m_Types)
        if (type.meal && !type.meal->leaves.empty()) GetNumber(type.meal->leaves); // throws if there is no such item
}

std::uint16_t ItemTypes::GetNumber(const std::string& id) const
{
    for (std::size_t i = 0; i < m_Types.size(); ++i)
        if (m_Types[i].id == id) return static_cast<std::uint16_t>(i);
    throw std::runtime_error("There is no item \"" + id + "\" in items.json");
}
