#include "vox/ui/UiRenderer.h"

#include "Font.h"

#include <glad/gl.h>
#include <vector>

namespace vox
{
    // The letters, and one more place that is filled, for boxes.
    static constexpr glm::ivec2 imageSize{(glyphCount + 1) * glyphWidth, glyphHeight};

    // White, so that a color multiplied with it stays the same. Around the letters nothing can be seen.
    static std::vector<unsigned char> CreateLetterPixels()
    {
        std::vector<unsigned char> pixels(imageSize.x * imageSize.y * 4, 255);
        for (int x = 0; x < glyphCount * glyphWidth; ++x)
            for (int y = 0; y < glyphHeight; ++y)
            {
                const bool isFilled = font[x / glyphWidth][x % glyphWidth] >> y & 1;
                if (!isFilled) pixels[(y * imageSize.x + x) * 4 + 3] = 0;
            }
        return pixels;
    }

    UiRenderer::UiRenderer()
        : m_Shader(SHADER_FOLDER "ui.vert", SHADER_FOLDER "ui.frag"),
          m_Letters(imageSize, CreateLetterPixels().data())
    {
        glCreateVertexArrays(1, &m_EmptyVertexArray);
    }

    UiRenderer::~UiRenderer()
    {
        glDeleteVertexArrays(1, &m_EmptyVertexArray);
    }

    void UiRenderer::Draw(const Ui& ui, glm::ivec2 windowSize)
    {
        if (windowSize.x <= 0 || windowSize.y <= 0) return; // the window is minimized

        m_Shader.Use();
        m_Shader.Set("pixelSize", 2.0f * static_cast<float>(ui.m_Scale) / glm::vec2(windowSize)); // the screen goes from -1 to 1
        glEnable(GL_BLEND); // mixes with what is behind it
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glBindVertexArray(m_EmptyVertexArray);

        for (const UiGroup& group : ui.m_Groups) // in their order, so what was added later is in front
        {
            (group.image ? *group.image : m_Letters).Bind(0); // "binding = 0" in ui.frag
            m_QuadBuffer.SetData(group.quads.data(), group.quads.size() * sizeof(UiQuad));
            m_QuadBuffer.Bind(0); // "binding = 0" in ui.vert
            glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(group.quads.size())); // 4 corners for each
        }
        glDisable(GL_BLEND);
    }
}
