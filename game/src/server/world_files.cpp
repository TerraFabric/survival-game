#include "world_files.h"
#include <algorithm>
#include <cctype>
#include <engine/files.h>

static const std::string ending = ".json";

std::string worldFile(const std::string& folder, const std::string& name) { return folder + name + ending; }

std::string worldsFolder(int player) {
    const std::string number = std::to_string(player), name = player == 1 ? "worlds" : "worlds" + number;
    const bool isNew = !fileExists(userPath(name));
    const std::string folder = userFolder(name);
    if (isNew) {
        const std::string before = userPath("world" + number + ".json");
        for (auto [file, world] : {std::pair(before + ".old", "Old world"), std::pair(before, "My world")})
            if (fileExists(file)) writeFile(worldFile(folder, world), readFile(file));
    }
    return folder;
}

std::vector<std::string> worldsIn(const std::string& folder) {
    std::vector<std::string> names = filesIn(folder, ending);
    for (std::string& name : names) name.resize(name.size() - ending.size());
    return names;
}

void deleteWorld(const std::string& folder, const std::string& name) { removeFile(worldFile(folder, name)); }

std::string newWorldName(const std::string& folder) {
    std::string name = "My world";
    for (int i = 2; fileExists(worldFile(folder, name)); ++i) name = "My world " + std::to_string(i);
    return name;
}

std::string worldNameProblem(const std::string& folder, const std::string& name) {
    if (name.find_first_not_of(' ') == std::string::npos) return "Give your world a name first.";
    // What Windows doesn't allow in the name of a file
    if (name.find_first_of("\\/:*?\"<>|") != std::string::npos) return "A name can't have any of these: \\ / : * ? \" < > |";
    if (name.front() == ' ' || name.front() == '.' || name.back() == ' ' || name.back() == '.') return "A name can't start or end with a space or a dot.";
    std::string start = name.substr(0, name.find('.'));
    std::transform(start.begin(), start.end(), start.begin(), [](unsigned char letter) { return char(std::toupper(letter)); });
    const bool isPort = start.size() == 4 && (start.starts_with("COM") || start.starts_with("LPT")) && std::isdigit(static_cast<unsigned char>(start[3]));
    if (isPort || start == "CON" || start == "PRN" || start == "AUX" || start == "NUL") return "Windows keeps this name for itself. Choose another one.";
    if (fileExists(worldFile(folder, name))) return "You already have a world with this name.";
    return "";
}
