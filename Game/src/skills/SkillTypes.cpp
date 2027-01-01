#include "skills/SkillTypes.h"

#include "data/DataFile.h"

#include <nlohmann/json.hpp>

#include <stdexcept>

SkillTypes::SkillTypes(const std::string& path)
{
    m_Hash = ReadDataFile(path, [this](const std::string& id, const nlohmann::json& json) {
        m_Types.push_back({id, json.at("name").get<std::string>(), json.at("icon").get<std::string>()}); // "at" throws if it isn't there
    });
}

std::uint16_t SkillTypes::GetNumber(const std::string& id) const
{
    for (std::size_t i = 0; i < m_Types.size(); ++i)
        if (m_Types[i].id == id) return static_cast<std::uint16_t>(i);
    throw std::runtime_error("There is no skill \"" + id + "\" in skills.json");
}
