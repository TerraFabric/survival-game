#pragma once

#include "vox/core/ClientOnly.h"

#include "vox/rendering/Shader.h"
#include "vox/rendering/StorageBuffer.h"
#include "vox/rendering/Texture.h"
#include "vox/ui/Ui.h"

#include <glm/glm.hpp>

namespace vox
{
    // Draws a Ui over what is already in the window. It needs OpenGL, so create it after the Window and destroy it before.
    class UiRenderer
    {
    public:
        UiRenderer();
        ~UiRenderer();
        UiRenderer(const UiRenderer &) = delete;
        UiRenderer &operator=(const UiRenderer&) = delete;

        void Draw(const Ui& ui, glm::ivec2 windowSize);

    private:
        Shader m_Shader;
        Texture m_Letters;  // all of them side by side, in white
        StorageBuffer m_QuadBuffer;
        unsigned int m_EmptyVertexArray = 0; // the shader makes the corners by itself
    };
}