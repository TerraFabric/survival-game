#include "vox/rendering/BrightnessTexture.h"

#include <glad/gl.h>

namespace vox
{
    BrightnessTexture::~BrightnessTexture()
    {
        glDeleteTextures(1, &m_ID); // 0 is ignored
    }

    void BrightnessTexture::Update(const Brightness& brightness)
    {
        if (brightness.size != m_Size) // the size of a texture can't change, so make a new one
        {
            glDeleteTextures(1, &m_ID);
            glCreateTextures(GL_TEXTURE_2D, 1, &m_ID);
            glTextureStorage2D(m_ID, 1, GL_R8, brightness.size.x, brightness.size.y);
            glTextureParameteri(m_ID, GL_TEXTURE_MIN_FILTER, GL_LINEAR); // blends between the cells
            glTextureParameteri(m_ID, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTextureParameteri(m_ID, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER); // beyond them there is one color
            glTextureParameteri(m_ID, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
            m_Size = brightness.size;
        }

        const float beyond[] = {brightness.beyond, 0, 0, 1};
        glTextureParameterfv(m_ID, GL_TEXTURE_BORDER_COLOR, beyond);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // OpenGL expects each row to start at a multiple of 4 bytes, and ours don't
        glTextureSubImage2D(m_ID, 0, 0, 0, m_Size.x, m_Size.y, GL_RED, GL_UNSIGNED_BYTE, brightness.cells.data());
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    }

    void BrightnessTexture::Bind(unsigned int slot) const
    {
        glBindTextureUnit(slot, m_ID);
    }
}
