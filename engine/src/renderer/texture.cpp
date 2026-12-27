#include "engine/renderer/texture.h"
#include <glad/glad.h>

Texture::Texture(const Image& image) : width(image.width), height(image.height) {
    glCreateTextures(GL_TEXTURE_2D, 1, &id);
    glTextureStorage2D(id, 1, GL_RGBA8, width, height);
    glTextureSubImage2D(id, 0, 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, image.pixels.data());

    // NEAREST keeps the pixels sharp when a sprite is drawn bigger than its image.
    glTextureParameteri(id, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTextureParameteri(id, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    // For the ground: next to the image comes its mirror image, so the colors fit where they meet.
    glTextureParameteri(id, GL_TEXTURE_WRAP_S, GL_MIRRORED_REPEAT);
    glTextureParameteri(id, GL_TEXTURE_WRAP_T, GL_MIRRORED_REPEAT);
}

Texture::~Texture() { glDeleteTextures(1, &id); }
