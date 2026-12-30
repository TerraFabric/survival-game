#pragma once

#include "vox/core/ClientOnly.h"

#include <glm/glm.hpp>

namespace vox
{
    // A picture that we draw into instead of the window.
    class Framebuffer
    {
    public:
        enum class Kind
        {
            Color,
            World // also which way the surface at each pixel faces (its normal), and how far away it is
        };

        explicit Framebuffer(Kind kind);
        ~Framebuffer();
        Framebuffer(const Framebuffer &) = delete;
        Framebuffer &operator=(const Framebuffer &) = delete;

        void Resize(glm::ivec2 size);              // does nothing if it already has this size
        void Bind() const;                         // from here on, everything is drawn into it
        void BindColor(unsigned int slot) const;   // so a shader can read it
        void BindNormals(unsigned int slot) const; // only Kind::World has these two
        void BindDepth(unsigned int slot) const;
        glm::ivec2 GetSize() const { return m_Size; }

        static void BindWindow(glm::ivec2 size);   // back to drawing into the window

    private:
        void DeleteTextures();

        Kind m_Kind;
        unsigned int m_ID = 0;
        unsigned int m_Color = 0;
        unsigned int m_Normals = 0;
        unsigned int m_Depth = 0;
        glm::ivec2 m_Size{0};
    };
}
