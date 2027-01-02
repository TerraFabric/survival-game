#include "vox/rendering/Framebuffer.h"

#include <glad/gl.h>

namespace vox
{
    Framebuffer::Framebuffer(Kind kind)
        : m_Kind(kind)
    {
        glCreateFramebuffers(1, &m_ID);
        if (m_Kind == Kind::World) // the shader writes two colors, "location = 0" and "location = 1"
        {
            const GLenum outputs[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
            glNamedFramebufferDrawBuffers(m_ID, 2, outputs);
        }
    }

    Framebuffer::~Framebuffer()
    {
        DeleteTextures();
        glDeleteFramebuffers(1, &m_ID);
    }

    void Framebuffer::Resize(glm::ivec2 size)
    {
        if (size == m_Size) return;
        m_Size = size;
        DeleteTextures(); // the size of a texture can't change, so make new ones

        glCreateTextures(GL_TEXTURE_2D, 1, &m_Color);
        glTextureStorage2D(m_Color, 1, GL_RGBA8, size.x, size.y);
        glTextureParameteri(m_Color, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glNamedFramebufferTexture(m_ID, GL_COLOR_ATTACHMENT0, m_Color, 0);

        if (m_Kind == Kind::Color) return;

        glCreateTextures(GL_TEXTURE_2D, 1, &m_Normals);
        glTextureStorage2D(m_Normals, 1, GL_RGBA8, size.x, size.y);
        glNamedFramebufferTexture(m_ID, GL_COLOR_ATTACHMENT1, m_Normals, 0);

        glCreateTextures(GL_TEXTURE_2D, 1, &m_Depth);
        glTextureStorage2D(m_Depth, 1, GL_DEPTH24_STENCIL8, size.x, size.y); // the stencil is for Renderer::DrawHidden
        glNamedFramebufferTexture(m_ID, GL_DEPTH_STENCIL_ATTACHMENT, m_Depth, 0);
    }

    void Framebuffer::Bind() const
    {
        glBindFramebuffer(GL_FRAMEBUFFER, m_ID);
        glViewport(0, 0, m_Size.x, m_Size.y);
    }

    void Framebuffer::BindColor(unsigned int slot) const
    {
        glBindTextureUnit(slot, m_Color);
    }

    void Framebuffer::BindNormals(unsigned int slot) const
    {
        glBindTextureUnit(slot, m_Normals);
    }

    void Framebuffer::BindDepth(unsigned int slot) const
    {
        glBindTextureUnit(slot, m_Depth);
    }

    void Framebuffer::BindWindow(glm::ivec2 size)
    {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, size.x, size.y);
    }

    void Framebuffer::DeleteTextures()
    {
        glDeleteTextures(1, &m_Color);
        glDeleteTextures(1, &m_Normals); // 0 is ignored
        glDeleteTextures(1, &m_Depth);
    }
}
