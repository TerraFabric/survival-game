#pragma once

#include <nlohmann/json_fwd.hpp>

#include <functional>
#include <string>

// Reads a file of assets/data. They all look the same: a block for each id, such as { "axe": { ... }, "rope": { ... } }.
// Calls readBlock for each one, sorted by id, so the order in the file doesn't matter. If readBlock throws, the message gets the file and the id.
// Returns a hash: a short text that is different when anything in the file is different.
std::string ReadDataFile(const std::string& path, const std::function<void(const std::string& id, const nlohmann::json& json)>& readBlock);
