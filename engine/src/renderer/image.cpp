#include "engine/renderer/image.h"
#include <SDL3/SDL.h>
#include <stdexcept>
#include <string>

Image::Image(const char* pngPath) {
    // Read the file, then have SDL write every pixel as 4 bytes: red, green, blue, alpha.
    SDL_Surface* file = SDL_LoadPNG(pngPath);
    if (file) {
        width = file->w;
        height = file->h;
        pixels.resize(size_t(width) * height);
    }
    bool ok = file && SDL_ConvertPixels(width, height, file->format, file->pixels, file->pitch,
                                        SDL_PIXELFORMAT_RGBA32, pixels.data(), width * 4);
    SDL_DestroySurface(file);
    if (!ok) throw std::runtime_error(std::string("Could not load ") + pngPath + ": " + SDL_GetError());
}

glm::vec3 Image::color(int x, int y) const {
    return glm::vec3(pixels[size_t(y) * width + x]) / 255.0f;
}
