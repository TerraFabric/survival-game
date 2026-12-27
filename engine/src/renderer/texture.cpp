#include "engine/renderer/texture.h"
#include <glad/glad.h>
#include <algorithm>
#include <bit>

Texture::Texture(const Image& image, bool onModel) : width(image.width), height(image.height) {
    const int copies = onModel ? std::bit_width(unsigned(std::max(width, height))) : 1; // each half as large, down to one pixel
    glCreateTextures(GL_TEXTURE_2D, 1, &id);
    glTextureStorage2D(id, copies, GL_RGBA8, width, height);
    glTextureSubImage2D(id, 0, 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, image.pixels.data());
    if (onModel) glGenerateTextureMipmap(id);

    // NEAREST keeps the pixels sharp when it is drawn bigger than its image.
    glTextureParameteri(id, GL_TEXTURE_MIN_FILTER, onModel ? GL_NEAREST_MIPMAP_NEAREST : GL_NEAREST);
    glTextureParameteri(id, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    // For the ground: next to the image comes its mirror image, so the colors fit where they meet.
    const GLint wrap = onModel ? GL_REPEAT : GL_MIRRORED_REPEAT;
    glTextureParameteri(id, GL_TEXTURE_WRAP_S, wrap);
    glTextureParameteri(id, GL_TEXTURE_WRAP_T, wrap);
}

Texture::~Texture() { glDeleteTextures(1, &id); }
