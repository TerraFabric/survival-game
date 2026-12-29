#pragma once
#include <string>
#include <vector>

// The saved worlds. Each one is a file in the same folder, and the name of the file is the name of the world.

const int longestWorldName = 24; // letters

// The folder of this player, see --player in main.cpp. The first time, it gets a copy of the worlds from before they had names.
std::string worldsFolder(int player);
std::vector<std::string> worldsIn(const std::string& folder); // their names. The one that was played last comes first
std::string worldFile(const std::string& folder, const std::string& name);
void deleteWorld(const std::string& folder, const std::string& name); // for good. Throws if that is not possible

std::string newWorldName(const std::string& folder); // "My world", or "My world 2" if there is one, and so on
std::string worldNameProblem(const std::string& folder, const std::string& name); // why a new world can't have this name, or empty
