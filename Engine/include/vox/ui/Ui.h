#pragma once

#include "vox/core/ClientOnly.h"

#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <vector>

namespace vox
{
    class Texture;

    // A rectangle on the screen, and which part of the image with the letters is on it. Must match ui.vert.
    struct UiQuad
    {
        glm::vec2 position;
        glm::vec2 size;
        glm::vec4 color;
        glm::vec2 imagePosition;
        glm::vec2 imageSize;
    };

    // Quads that come after each other and use the same image. Each group is drawn at once.
    struct UiGroup
    {
        std::shared_ptr<const Texture> image; // none: the letters of the engine
        std::vector<UiQuad> quads;
    };

    // Data of the scene: flat boxes, images and text over the world. It is empty in each new frame, so draw what you need in every one.
    // It works in pixels of its own, from the top left corner. Each covers a whole number of window pixels.
    class Ui
    {
    public:
        static constexpr int textHeight = 7;
        static int GetTextWidth(const std::string& text);

        // What is drawn later is in front. The last number of a color is how solid it is: 0 can't be seen
        void Box(glm::ivec2 position, glm::ivec2 size, glm::vec4 color);
        void Text(glm::ivec2 position, const std::string& text, glm::vec4 color); // only English letters, other become "?"

        // A part of an image: from this pixel, and this many. The tint is multiplied with its colors, so white changes nothing. scale: how many of ours each of its pixels covers
        void Image(glm::ivec2 position, const std::shared_ptr<const Texture>& image, glm::ivec2 imagePosition, glm::ivec2 size, glm::vec4 tint = glm::vec4(1), int scale = 1);

        // All that is drawn from now on is turned a bit around this point, like a paper that lies there carelessly.
        // 0.05 moves something 5 pixels down for every 100 to the right. Only for small numbers, and in whole pixels, so letters stay sharp.
        void SetTilt(glm::ivec2 middle, float tilt);
        void ResetTilt() { SetTilt({0, 0}, 0); }

        glm::ivec2 GetSize() const { return m_Size; }
        glm::ivec2 GetMouse() const; // while something is tilted: where it would be on the straight one
        bool IsMouseOver(glm::ivec2 position, glm::ivec2 size) const;
        void HideMouse(bool hidden) { m_MouseHidden = hidden; } // while it is, IsMouseOver is false, such as for what lies below something else
        glm::ivec2 GetWindowSize() const { return m_WindowSize; } // in window pixels
        int GetScale() const { return m_Scale; }                  // how many window pixels one of ours covers

    private:
        friend class Application;
        friend class UiRenderer;
        void Begin(glm::ivec2 windowSize, glm::vec2 mouse); // starts a new frame

        void Add(const std::shared_ptr<const Texture>& image, const UiQuad& quad);
        int GetShift(int distance) const; // how far the tilt moves something that is this far from the middle

        std::vector<UiGroup> m_Groups;
        int m_Scale = 1; // how many window pixels one of ours covers
        glm::ivec2 m_Size{0};
        glm::ivec2 m_Mouse{0};
        glm::ivec2 m_WindowSize{0};
        glm::ivec2 m_TiltMiddle{0};
        float m_Tilt = 0;
        bool m_MouseHidden = false;
    };
}
