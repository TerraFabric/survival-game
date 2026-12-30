#include "vox/rendering/Texture.h"

#include <glad/gl.h>
#include <algorithm>
#include <bit>

namespace vox
{
    Texture::Texture(glm::ivec2 size, const unsigned char *pixels)
        : m_Size(size)
    {
        // Smaller copies, each half as large, down to one pixel. Without them, it would flicker when it is drawn smaller.
        const int copies = std::bit_width(static_cast<unsigned int>(std::max(size.x, size.y)));

        glCreateTextures(GL_TEXTURE_2D, 1, &m_ID);
        glTextureStorage2D(m_ID, copies, GL_RGBA8, size.x, size.y);
        glTextureSubImage2D(m_ID, 0, 0, 0, size.x, size.y, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        glGenerateTextureMipmap(m_ID);

        // NEAREST doesn't blend pixels, so they stay sharp.
        glTextureParameteri(m_ID, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_NEAREST);
        glTextureParameteri(m_ID, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        // Outside of the image it starts again.
        glTextureParameteri(m_ID, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTextureParameteri(m_ID, GL_TEXTURE_WRAP_T, GL_REPEAT);
    }

    Texture::~Texture()
    {
        glDeleteTextures(1, &m_ID);
    }

    void Texture::Bind(unsigned int slot) const
    {
        glBindTextureUnit(slot, m_ID);
    }
}
