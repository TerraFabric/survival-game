#include "needs/NeedTypes.h"

#include "data/DataFile.h"

#include <nlohmann/json.hpp>

#include <stdexcept>

static std::vector<Mood> ReadMoods(const nlohmann::json& levels)
{
    std::vector<Mood> moods;
    for (const nlohmann::json& json : levels)
    {
        const Mood mood{json.at("from").get<float>(), json.at("name").get<std::string>(), json.at("about").get<std::string>()};
        const float before = moods.empty() ? 0 : moods.back().from;
        if (mood.from <= before || mood.from > worstNeed) throw std::runtime_error("\"from\" of \"" + mood.name + "\" has to be more than the one before, and at most 100");
        moods.push_back(mood);
    }
    if (moods.empty()) throw std::runtime_error("it needs at least one level");
    return moods;
}

NeedTypes::NeedTypes(const std::string& path)
{
    m_Hash = ReadDataFile(path, [this](const std::string& id, const nlohmann::json& json) { // "at" throws if it isn't there
        m_Types.push_back({id, json.at("icon").get<std::string>(), json.at("perMinute").get<float>(), ReadMoods(json.at("levels"))});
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
