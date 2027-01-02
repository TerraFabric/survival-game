#include "skills/SkillTypes.h"

#include "data/DataFile.h"
#include "skills/Skills.h"

#include <nlohmann/json.hpp>

#include <stdexcept>
#include <string>

SkillTypes::SkillTypes(const std::string& path)
{
    m_Hash = ReadDataFile(path, [this](const std::string& id, const nlohmann::json& json) {
        const auto read = [&](const char* name) { return json.at(name).get<std::string>(); }; // "at" throws if it isn't there
        const int start = json.value("start", 0);
        if (start < 0 || start > maxLevel) throw std::runtime_error("\"start\" has to be from 0 to " + std::to_string(maxLevel));
        m_Types.push_back({id, read("name"), read("icon"), start});
    });
}

std::uint16_t SkillTypes::GetNumber(const std::string& id) const
{
    for (std::size_t i = 0; i < m_Types.size(); ++i)
        if (m_Types[i].id == id) return static_cast<std::uint16_t>(i);
    throw std::runtime_error("There is no skill \"" + id + "\" in skills.json");
}
