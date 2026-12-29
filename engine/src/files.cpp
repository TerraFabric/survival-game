#include "engine/files.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <functional>
#include <stdexcept>
#include <utility>

#ifdef PROJECT_FOLDER
std::string assetPath(const std::string& name) { return PROJECT_FOLDER "/assets/" + name; }
std::string shaderPath(const std::string& name) { return PROJECT_FOLDER "/engine/shaders/" + name; }
#else
std::string assetPath(const std::string& name) { return SDL_GetBasePath() + ("assets/" + name); }
std::string shaderPath(const std::string& name) { return SDL_GetBasePath() + ("shaders/" + name); }
#endif

std::string userPath(const std::string& name) {
    char* folder = SDL_GetPrefPath("", "Survival game"); // also makes the folder. On Windows it is in AppData/Roaming
    if (!folder) throw std::runtime_error(std::string("Could not make a folder for the game's own files: ") + SDL_GetError());
    std::string path = folder + name;
    SDL_free(folder);
    return path;
}

std::string userFolder(const std::string& name) {
    const std::string path = userPath(name);
    if (!SDL_CreateDirectory(path.c_str())) throw std::runtime_error("Could not make the folder " + path); // fine if it is already there
    return path + "/";
}

std::vector<std::string> filesIn(const std::string& folder, const std::string& ending) {
    std::vector<std::pair<SDL_Time, std::string>> found;
    int count = 0;
    char** names = SDL_GlobDirectory(folder.c_str(), nullptr, 0, &count);
    for (int i = 0; i < count; ++i) {
        SDL_PathInfo info;
        if (std::string(names[i]).ends_with(ending) && SDL_GetPathInfo((folder + names[i]).c_str(), &info) && info.type == SDL_PATHTYPE_FILE)
            found.push_back({info.modify_time, names[i]});
    }
    SDL_free(names);
    std::sort(found.begin(), found.end(), std::greater<>());
    std::vector<std::string> sorted;
    for (const auto& [time, name] : found) sorted.push_back(name);
    return sorted;
}

bool fileExists(const std::string& path) { return SDL_GetPathInfo(path.c_str(), nullptr); }

void writeFile(const std::string& path, const std::string& text) {
    if (!SDL_SaveFile(path.c_str(), text.data(), text.size())) throw std::runtime_error("Could not write " + path);
}

void removeFile(const std::string& path) {
    if (!SDL_RemovePath(path.c_str())) throw std::runtime_error("Could not remove " + path);
}

void makeFolder(const std::string& path) {
    if (!SDL_CreateDirectory(path.c_str())) throw std::runtime_error("Could not make the folder " + path);
}

void moveFile(const std::string& from, const std::string& to) {
    if (!SDL_RenamePath(from.c_str(), to.c_str())) throw std::runtime_error("Could not write " + to);
}

// With SDL, because it also opens folders with letters such as ã in their name.
std::string readFile(const std::string& path) {
    size_t size = 0;
    void* data = SDL_LoadFile(path.c_str(), &size);
    if (!data) throw std::runtime_error("Could not open " + path);
    std::string text(static_cast<const char*>(data), size);
    SDL_free(data);
    return text;
}

void showError(const std::string& text) {
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Survival game", text.c_str(), nullptr);
}
