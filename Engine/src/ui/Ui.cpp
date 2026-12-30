#include "vox/ui/Ui.h"

#include "Font.h"

#include <algorithm>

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
        m_Quads.push_back({position, size, color, white, {0, 0}});
    }

    void Ui::Text(glm::ivec2 position, const std::string& text, glm::vec4 color)
    {
        for (char letter : text)
        {
            const Glyph glyph = FindGlyph(letter);
            const glm::vec2 size(glyph.width, glyphHeight);
            const glm::vec2 inImage(glyph.number * glyphWidth + glyph.firstColumn, 0);
            if (letter != ' ')
                m_Quads.push_back({position, size, color, inImage, size});
            position.x += glyph.width + 1;
        }
    }

    void Ui::Begin(glm::ivec2 windowSize, glm::vec2 mouse)
    {
        m_Quads.clear();
        m_Scale = std::max(1, std::min(windowSize.x / smallestSize.x, windowSize.y / smallestSize.y));
        m_Size = windowSize / m_Scale;
        m_Mouse = glm::ivec2(glm::floor(mouse / static_cast<float>(m_Scale)));
    }
}