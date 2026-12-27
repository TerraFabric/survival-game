#include "engine/renderer/image.h"
#include <SDL3/SDL.h>
#include <stdexcept>
#include <string>

// Has SDL write every pixel as 4 bytes: red, green, blue, alpha.
static void copyPixels(Image& image, SDL_Surface* file, const std::string& name) {
    if (file) {
        image.width = file->w;
        image.height = file->h;
        image.pixels.resize(size_t(file->w) * file->h);
    }
    bool ok = file && SDL_ConvertPixels(file->w, file->h, file->format, file->pixels, file->pitch,
                                        SDL_PIXELFORMAT_RGBA32, image.pixels.data(), file->w * 4);
    SDL_DestroySurface(file);
    if (!ok) throw std::runtime_error("Could not load " + name + ": " + SDL_GetError());
}

Image::Image(const std::string& pngPath) { copyPixels(*this, SDL_LoadPNG(pngPath.c_str()), pngPath); }

Image::Image(const void* png, size_t size) {
    copyPixels(*this, SDL_LoadPNG_IO(SDL_IOFromConstMem(png, size), true), "an image inside another file");
}

glm::vec3 Image::color(int x, int y) const {
    return glm::vec3(pixels[size_t(y) * width + x]) / 255.0f;
}
