#pragma once
#include <string>
#include <vector>

// Where the game's files are. A Debug build reads them straight from the project folder, so a change needs no copying.
// A Release build looks next to the .exe, so the folder works on any computer.
std::string assetPath(const std::string& name);  // such as "props/props.glb"
std::string shaderPath(const std::string& name);

// In a folder of this user, for what the game has to remember. It is not in the game's own folder.
std::string userPath(const std::string& name);

std::string userFolder(const std::string& name);  // the same for a folder in there. Makes it if needed, and ends with a /
std::vector<std::string> filesIn(const std::string& folder, const std::string& ending); // only their names. The last one that was written comes first

bool fileExists(const std::string& path);
void writeFile(const std::string& path, const std::string& text); // instead of what was in it. Throws if that is not possible
void removeFile(const std::string& path); // throws if it is still there after that
void makeFolder(const std::string& path); // also the ones around it. Fine if it is already there. Throws too
void moveFile(const std::string& from, const std::string& to);        // instead of what was there. Throws too
std::string readFile(const std::string& path); // all of it. Throws if it isn't there
void showError(const std::string& text);       // in a small window, for when the game can't go on
