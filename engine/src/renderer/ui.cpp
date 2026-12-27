#include "engine/renderer/ui.h"
#include "font.h"
#include "shader.h"
#include <algorithm>
#include <glad/glad.h>

// All letters side by side in one image, then a filled one that boxes use.
static const int imageWidth = (glyphCount + 1) * glyphWidth;

Ui::Ui() : shader(std::make_unique<Shader>(SHADERS "ui.vert", SHADERS "ui.frag")) {
    std::vector<unsigned char> image(imageWidth * glyphHeight, 255);
    for (int x = 0; x < glyphCount * glyphWidth; ++x)
        for (int y = 0; y < glyphHeight; ++y)
            image[y * imageWidth + x] = (font[x / glyphWidth][x % glyphWidth] >> y & 1) ? 255 : 0;

    glCreateTextures(GL_TEXTURE_2D, 1, &fontTexture);
    glTextureStorage2D(fontTexture, 1, GL_R8, imageWidth, glyphHeight);
    glTextureSubImage2D(fontTexture, 0, 0, 0, imageWidth, glyphHeight, GL_RED, GL_UNSIGNED_BYTE, image.data());
    glCreateBuffers(1, &quadBuffer);
    glCreateVertexArrays(1, &emptyVertexArray);
}

Ui::~Ui() {
    glDeleteTextures(1, &fontTexture);
    glDeleteBuffers(1, &quadBuffer);
    glDeleteVertexArrays(1, &emptyVertexArray);
}

int Ui::scale(glm::ivec2 windowSize) {
    int byHeight = int(glm::round(windowSize.y / pixelsInHeight));
    return std::max(1, std::min(byHeight, windowSize.x / leastWidth));
}

// Which letter of the font to use, and which of its columns have pixels, so an i takes less room than an m.
struct Glyph {
    int number = 0, first = 0, width = 2; // a space
};
static Glyph findGlyph(char letter) {
    Glyph glyph;
    glyph.number = letter - ' ';
    if (glyph.number < 0 || glyph.number >= glyphCount) glyph.number = '?' - ' ';
    if (glyph.number == 0) return glyph;
    int last = glyphWidth - 1;
    while (font[glyph.number][glyph.first] == 0) ++glyph.first;
    while (font[glyph.number][last] == 0) --last;
    glyph.width = last - glyph.first + 1;
    return glyph;
}

int Ui::textWidth(const std::string& text) {
    int width = 0;
    for (char letter : text) width += findGlyph(letter).width + 1;
    return width;
}

void Ui::box(glm::ivec2 position, glm::ivec2 size, glm::vec4 color) {
    quads.push_back({position, size, color, {glyphCount * glyphWidth + 1, 1}, {0, 0}});
}

void Ui::text(glm::ivec2 position, const std::string& text, glm::vec4 color) {
    for (char letter : text) {
        Glyph glyph = findGlyph(letter);
        glm::vec2 size(glyph.width, glyphHeight);
        if (letter != ' ') quads.push_back({position, size, color, {glyph.number * glyphWidth + glyph.first, 0}, size});
        position.x += glyph.width + 1;
    }
}

void Ui::present(glm::ivec2 windowSize) {
    if (quads.empty()) return;
    shader->set("pixel", 2.0f * float(scale(windowSize)) / glm::vec2(windowSize)); // the screen goes from -1 to 1, so 2 wide
    shader->use();
    glNamedBufferData(quadBuffer, quads.size() * sizeof(Quad), quads.data(), GL_STREAM_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, quadBuffer);
    glBindTextureUnit(0, fontTexture);
    glBindVertexArray(emptyVertexArray);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, GLsizei(quads.size()));
    glDisable(GL_BLEND);
    quads.clear();
}
