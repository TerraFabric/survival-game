#include "version.h"
#include "game_version.h"
#include <engine/files.h>
#include <format>

static std::string makeVersion() {
    std::string all = GAME_VERSION;
    for (const char* file : {"needs.json", "body.json", "sicknesses.json", "wounds.json", "zombies.json", "items.json", "appearance.json", "skills.json", "professions.json", "buildings.json", "recipes.json", "trees.json", "plants.json", "grounds.json"}) all += readFile(assetPath(std::string("data/") + file));

    // A hash (FNV-1a): mixes all letters into one number, that is different after any change.
    unsigned hash = 2166136261u;
    for (unsigned char letter : all)
        if (letter != '\r') hash = (hash ^ letter) * 16777619u; // Git can add these on another computer
    return std::format("{:08x}", hash);
}

const std::string& gameVersion() {
    static const std::string version = makeVersion();
    return version;
}
