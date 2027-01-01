#include "needs/NeedTypes.h"

#include "data/DataFile.h"

#include <nlohmann/json.hpp>

#include <stdexcept>

static float ReadEffect(const nlohmann::json& json, const char* name)
{
    const float left = json.value(name, 1.0f); // "value" takes the second one if it isn't there
    if (left <= 0 || left > 1) throw std::runtime_error("\"" + std::string(name) + "\" has to be more than 0, and at most 1");
    return left;
}

static Mood ReadMood(const nlohmann::json& json, const NeedTypes& needs)
{
    Mood mood{json.at("from").get<float>(), json.at("name").get<std::string>(), json.at("about").get<std::string>()}; // "at" throws if it isn't there
    mood.effects = {ReadEffect(json, "carrying"), ReadEffect(json, "working"), ReadEffect(json, "walking")};
    const nlohmann::json adds = json.value("adds", nlohmann::json::object()); // items() needs one that stays
    for (const auto& [need, perMinute] : adds.items())
        mood.adds.push_back({needs.GetNumber(need), perMinute.get<float>()}); // throws if there is no such need
    return mood;
}

static std::vector<Mood> ReadMoods(const nlohmann::json& levels, const NeedTypes& needs)
{
    std::vector<Mood> moods;
    for (const nlohmann::json& json : levels)
    {
        const float before = moods.empty() ? 0 : moods.back().from;
        moods.push_back(ReadMood(json, needs));
        if (moods.back().from <= before || moods.back().from > worstNeed) throw std::runtime_error("\"from\" of \"" + moods.back().name + "\" has to be more than the one before, and at most 100");
    }
    if (moods.empty()) throw std::runtime_error("it needs at least one level");
    return moods;
}

NeedTypes::NeedTypes(const std::string& path)
{
    // First only which ones there are, because they name each other.
    m_Hash = ReadDataFile(path, [this](const std::string& id, const nlohmann::json&) { m_Types.push_back({id}); });
    ReadDataFile(path, [this](const std::string& id, const nlohmann::json& json) {
        m_Types[GetNumber(id)] = {id, json.at("icon").get<std::string>(), json.at("perMinute").get<float>(), ReadMoods(json.at("levels"), *this)};
    });
}

std::uint16_t NeedTypes::GetNumber(const std::string& id) const
{
    for (std::size_t i = 0; i < m_Types.size(); ++i)
        if (m_Types[i].id == id) return static_cast<std::uint16_t>(i);
    throw std::runtime_error("There is no need \"" + id + "\" in needs.json");
}

int GetMoodLevel(const NeedType& type, float need)
{
    int level = 0;
    while (level < static_cast<int>(type.moods.size()) && need >= type.moods[level].from) ++level;
    return level;
}
