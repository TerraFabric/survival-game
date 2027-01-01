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
    m_Hash = ReadDataFile(path, [this](const std::string&, const nlohmann::json& json) { // "at" throws if it isn't there
        m_Types.push_back({json.at("icon").get<std::string>(), json.at("perMinute").get<float>(), ReadMoods(json.at("levels"))});
    });
}

int GetMoodLevel(const NeedType& type, float need)
{
    int level = 0;
    while (level < static_cast<int>(type.moods.size()) && need >= type.moods[level].from) ++level;
    return level;
}
