#pragma once

#include "vox/core/ClientOnly.h"

#include <glm/glm.hpp>

namespace vox
{
    // An image in the graphics card's memory.
    class Texture
    {
    public:
        // 4 bytes for each pixel: red, green, blue and alpha. Row by row, from the top left.
        Texture(glm::ivec2 size, const unsigned char *pixels);
        ~Texture();
        Texture(const Texture &) = delete;
        Texture &operator=(const Texture &) = delete;

        void Bind(unsigned int slot) const; // so a shader can read it
        glm::ivec2 GetSize() const { return m_Size; }

    private:
        unsigned int m_ID = 0;
        glm::ivec2 m_Size;
    };
}
