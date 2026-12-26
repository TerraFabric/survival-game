#include "engine/renderer/texture.h"
#include <SDL3/SDL.h>
#include <glad/glad.h>
#include <stdexcept>
#include <string>

Texture::Texture(const char* pngPath) {
    // Read the file, then make sure every pixel is 4 bytes: red, green, blue, alpha.
    SDL_Surface* file = SDL_LoadPNG(pngPath);
    SDL_Surface* image = file ? SDL_ConvertSurface(file, SDL_PIXELFORMAT_RGBA32) : nullptr;
    SDL_DestroySurface(file);
    if (!image) throw std::runtime_error(std::string("Could not load ") + pngPath + ": " + SDL_GetError());

    width = image->w;
    height = image->h;
    glCreateTextures(GL_TEXTURE_2D, 1, &id);
    glTextureStorage2D(id, 1, GL_RGBA8, width, height);
    glTextureSubImage2D(id, 0, 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, image->pixels);
    SDL_DestroySurface(image);

    // NEAREST keeps the pixels sharp when a sprite is drawn bigger than its image.
    glTextureParameteri(id, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTextureParameteri(id, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTextureParameteri(id, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(id, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

Texture::~Texture() { glDeleteTextures(1, &id); }
