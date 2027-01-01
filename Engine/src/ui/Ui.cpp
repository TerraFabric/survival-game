#include "vox/ui/Ui.h"

#include "Font.h"

#include <algorithm>
#include <cmath>

namespace vox
{
    // At least this much fits into the window, unless it is very small. A larger number makes everything smaller.
    static constexpr glm::ivec2 smallestSize{640, 360};

    // Which letter of the font, and which of its columns have pixels. So an i takes less room than an m.
    struct Glyph
    {
        int number = 0;
        int firstColumn = 0;
        int width = 2; // of a space
    };

    static Glyph FindGlyph(char letter)
    {
        Glyph glyph;
        glyph.number = letter - ' ';
        if (glyph.number < 0 || glyph.number >= glyphCount)
            glyph.number = '?' - ' ';
        if (glyph.number == 0)
            return glyph; // a space has no pixels

        int lastColumn = glyphWidth - 1;
        while (font[glyph.number][glyph.firstColumn] == 0)
            ++glyph.firstColumn;
        while (font[glyph.number][lastColumn] == 0)
            --lastColumn;
        glyph.width = lastColumn - glyph.firstColumn + 1;
        return glyph;
    }

    int Ui::GetTextWidth(const std::string& text)
    {
        int width = 0;
        for (char letter : text)
            width += FindGlyph(letter).width + 1;
        return std::max(width - 1, 0); // no gap after the last one
    }

    void Ui::Box(glm::ivec2 position, glm::ivec2 size, glm::vec4 color)
    {
        const glm::vec2 white(glyphCount * glyphWidth, 0); // the filled place after the letters
        Add(nullptr, {position, size, color, white, {0, 0}});
    }

    void Ui::Text(glm::ivec2 position, const std::string& text, glm::vec4 color)
    {
        for (char letter : text)
        {
            const Glyph glyph = FindGlyph(letter);
            const glm::vec2 size(glyph.width, glyphHeight);
            const glm::vec2 inImage(glyph.number * glyphWidth + glyph.firstColumn, 0);
            if (letter != ' ')
                Add(nullptr, {position, size, color, inImage, size});
            position.x += glyph.width + 1;
        }
    }

    void Ui::Image(glm::ivec2 position, const std::shared_ptr<const Texture>& image, glm::ivec2 imagePosition, glm::ivec2 size, glm::vec4 tint, int scale)
    {
        Add(image, {position, size * scale, tint, imagePosition, size});
    }

    void Ui::Add(const std::shared_ptr<const Texture>& image, const UiQuad& quad)
    {
        if (m_Groups.empty() || m_Groups.back().image != image) m_Groups.push_back({image, {}});
        std::vector<UiQuad>& quads = m_Groups.back().quads;
        if (m_Tilt == 0)
        {
            quads.push_back(quad);
            return;
        }

        // Each column moves down or up, then each row to the side. What moves equally far stays in one piece.
        const glm::ivec2 start(quad.position), size(quad.size);
        const glm::vec2 imageStep = quad.imageSize / quad.size; // in the image, for each of our pixels. 0 for a box, it has the same color everywhere
        for (int x = 0, nextX = 0; x < size.x; x = nextX)
        {
            const int down = GetShift(start.x + x - m_TiltMiddle.x);
            while (nextX < size.x && GetShift(start.x + nextX - m_TiltMiddle.x) == down) ++nextX;
            for (int y = 0, nextY = 0; y < size.y; y = nextY)
            {
                const int top = start.y + down - m_TiltMiddle.y;
                const int left = GetShift(top + y);
                while (nextY < size.y && GetShift(top + nextY) == left) ++nextY;

                UiQuad piece = quad;
                piece.position = start + glm::ivec2(x - left, y + down);
                piece.size = glm::ivec2(nextX - x, nextY - y);
                piece.imagePosition += glm::vec2(x, y) * imageStep;
                piece.imageSize = piece.size * imageStep;
                quads.push_back(piece);
            }
        }
    }

    void Ui::SetTilt(glm::ivec2 middle, float tilt)
    {
        m_TiltMiddle = middle;
        m_Tilt = tilt;
    }

    int Ui::GetShift(int distance) const
    {
        return static_cast<int>(std::round(static_cast<float>(distance) * m_Tilt));
    }

    glm::ivec2 Ui::GetMouse() const
    {
        // The two steps of Add backwards
        glm::ivec2 mouse = m_Mouse;
        mouse.x += GetShift(mouse.y - m_TiltMiddle.y);
        mouse.y -= GetShift(mouse.x - m_TiltMiddle.x);
        return mouse;
    }

    bool Ui::IsMouseOver(glm::ivec2 position, glm::ivec2 size) const
    {
        if (m_MouseHidden) return false;
        const glm::ivec2 mouse = GetMouse();
        return mouse.x >= position.x && mouse.y >= position.y && mouse.x < position.x + size.x && mouse.y < position.y + size.y;
    }

    void Ui::Begin(glm::ivec2 windowSize, glm::vec2 mouse)
    {
        m_Groups.clear();
        ResetTilt();
        m_MouseHidden = false;
        m_Scale = std::max(1, std::min(windowSize.x / smallestSize.x, windowSize.y / smallestSize.y));
        m_Size = windowSize / m_Scale;
        m_Mouse = glm::ivec2(glm::floor(mouse / static_cast<float>(m_Scale)));
        m_WindowSize = windowSize;
    }
}
