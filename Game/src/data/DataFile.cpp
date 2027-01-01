#include "data/DataFile.h"

#include <nlohmann/json.hpp>

#include <cstdint>
#include <format>
#include <fstream>
#include <stdexcept>

// FNV-1a. Not std::hash, that one can be different on another system.
static std::string CreateHash(const std::string& text)
{
    std::uint32_t hash = 2166136261u;
    for (unsigned char letter : text) hash = (hash ^ letter) * 16777619u;
    return std::format("{:08x}", hash);
}

std::string ReadDataFile(const std::string& path, const std::function<void(const std::string& id, const nlohmann::json& json)>& readBlock)
{
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Can't open " + path);

    std::string id; // where we are, for the message
    try
    {
        const nlohmann::json json = nlohmann::json::parse(file);
        for (const auto& [key, value] : json.items())
        {
            id = key;
            readBlock(id, value);
        }
        return CreateHash(json.dump()); // without the spaces and line ends of the file
    }
    catch (const std::exception& error)
    {
        throw std::runtime_error(path + (id.empty() ? "" : ", \"" + id + "\"") + ": " + error.what());
    }
}
