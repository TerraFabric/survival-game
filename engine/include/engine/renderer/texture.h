#pragma once
#include "engine/renderer/image.h"

// An image in the graphics card's memory.
class Texture {
public:
    // onModel: it repeats next to itself, and has smaller copies for when it is drawn smaller, or it would flicker.
    explicit Texture(const Image& image, bool onModel = false);
    ~Texture();
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    unsigned int id = 0;
    int width = 0, height = 0;
};
