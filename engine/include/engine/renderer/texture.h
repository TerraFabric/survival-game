#pragma once
#include "engine/renderer/image.h"

// An image in the graphics card's memory.
class Texture {
public:
    explicit Texture(const Image& image);
    ~Texture();
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    unsigned int id = 0;
    int width = 0, height = 0;
};
