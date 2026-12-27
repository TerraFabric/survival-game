#include "engine/files.h"
#include <SDL3/SDL.h>
#include <stdexcept>

#ifdef PROJECT_FOLDER
std::string assetPath(const std::string& name) { return PROJECT_FOLDER "/assets/" + name; }
std::string shaderPath(const std::string& name) { return PROJECT_FOLDER "/engine/shaders/" + name; }
#else
std::string assetPath(const std::string& name) { return SDL_GetBasePath() + ("assets/" + name); }
std::string shaderPath(const std::string& name) { return SDL_GetBasePath() + ("shaders/" + name); }
#endif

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
