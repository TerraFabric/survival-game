#pragma once

#include "vox/core/ClientOnly.h"

#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace vox
{
    // A rectangle on the screen, and which part of the image with the letters is on it. Must match ui.vert.
    struct UiQuad
    {
        glm::vec2 position;
        glm::vec2 size;
        glm::vec4 color;
        glm::vec2 imagePosition;
        glm::vec2 imageSize;
    };

    // Data of the scene: flat boxes and text over the world. It is empty in each new frame, so draw what you need in every one.
    // It works in pixels of its own, from the top left corner. Each covers a whole number of window pixels.
    class Ui
    {
    public:
        static constexpr int textHeight = 7;
        static int GetTextWidth(const std::string& text);

        // What is drawn later is in front. The last number of a color is how solid it is: 0 can't be seen
        void Box(glm::ivec2 position, glm::ivec2 size, glm::vec4 color);
        void Text(glm::ivec2 position, const std::string& text, glm::vec4 color); // only English letters, other become "?"

        glm::ivec2 GetSize() const { return m_Size; }
        glm::ivec2 GetMouse() const { return m_Mouse; }

    private:
        friend class Application;
        friend class UiRenderer;
        void Begin(glm::ivec2 windowSize, glm::vec2 mouse); // starts a new frame

        std::vector<UiQuad> m_Quads;
        int m_Scale = 1; // how many window pixels one of ours covers
        glm::ivec2 m_Size{0};
        glm::ivec2 m_Mouse{0};
    };
}