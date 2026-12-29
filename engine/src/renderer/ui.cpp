#include "engine/renderer/ui.h"
#include "engine/renderer/image.h"
#include "engine/renderer/texture.h"
#include "font.h"
#include "shader.h"
#include <algorithm>
#include <glad/glad.h>

// All letters side by side in one image, then a filled one that boxes use.
static const int fontWidth = (glyphCount + 1) * glyphWidth;

// White letters, so that a tint gives them any color.
static std::vector<glm::u8vec4> fontPixels() {
    std::vector<glm::u8vec4> pixels(fontWidth * glyphHeight, glm::u8vec4(255));
    for (int x = 0; x < glyphCount * glyphWidth; ++x)
        for (int y = 0; y < glyphHeight; ++y)
            if (!(font[x / glyphWidth][x % glyphWidth] >> y & 1)) pixels[y * fontWidth + x].a = 0;
    return pixels;
}

static unsigned int makeTexture(int width, int height) {
    unsigned int texture;
    glCreateTextures(GL_TEXTURE_2D, 1, &texture);
    glTextureStorage2D(texture, 1, GL_RGBA8, width, height);
    return texture;
}

Ui::Ui() : shader(std::make_unique<Shader>("ui.vert", "ui.frag")) {
    texture = makeTexture(fontWidth, glyphHeight);
    glTextureSubImage2D(texture, 0, 0, 0, fontWidth, glyphHeight, GL_RGBA, GL_UNSIGNED_BYTE, fontPixels().data());
    glCreateBuffers(1, &quadBuffer);
    glCreateVertexArrays(1, &emptyVertexArray);
}

void Ui::useArt(const Image& image) {
    glDeleteTextures(1, &texture);
    fontStart = image.height;
    texture = makeTexture(std::max(image.width, fontWidth), image.height + glyphHeight);
    glTextureSubImage2D(texture, 0, 0, 0, image.width, image.height, GL_RGBA, GL_UNSIGNED_BYTE, image.pixels.data());
    glTextureSubImage2D(texture, 0, 0, fontStart, fontWidth, glyphHeight, GL_RGBA, GL_UNSIGNED_BYTE, fontPixels().data());
}

Ui::~Ui() {
    glDeleteTextures(1, &texture);
    glDeleteBuffers(1, &quadBuffer);
    glDeleteVertexArrays(1, &emptyVertexArray);
}

int Ui::scale(glm::ivec2 windowSize) {
    int byHeight = int(glm::round(windowSize.y / pixelsInHeight));
    return std::max(1, std::min({byHeight + extraScale, windowSize.x / leastWidth, std::max(byHeight, windowSize.y / leastHeight)}));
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

void Ui::add(Quad quad, unsigned int image) {
    quad.position.x = foldX + (quad.position.x - foldX) * foldPart;
    quad.size.x *= foldPart;
    quad.color = glm::vec4(glm::vec3(quad.color) * light, quad.color.a);
    if (groups.empty() || groups.back().texture != image) groups.push_back({image, {}});
    groups.back().quads.push_back(quad);
}

void Ui::box(glm::ivec2 position, glm::ivec2 size, glm::vec4 color) {
    add({position, size, color, {glyphCount * glyphWidth + 1, fontStart + 1}, {0, 0}});
}

void Ui::picture(glm::ivec2 position, glm::ivec2 size, glm::ivec2 artPosition, glm::ivec2 artSize, glm::vec4 tint) {
    add({position, size, tint, artPosition, artSize});
}

void Ui::picture(glm::ivec2 position, const Texture& picture, int pixelSize) {
    const glm::ivec2 size(picture.width, picture.height);
    add({position, size * pixelSize, glm::vec4(1), {0, 0}, size}, picture.id);
}

void Ui::text(glm::ivec2 position, const std::string& text, glm::vec4 color) {
    for (char letter : text) {
        Glyph glyph = findGlyph(letter);
        glm::vec2 size(glyph.width, glyphHeight);
        if (letter != ' ') add({position, size, color, {glyph.number * glyphWidth + glyph.first, fontStart}, size});
        position.x += glyph.width + 1;
    }
}

void Ui::present(glm::ivec2 windowSize) {
    if (groups.empty()) return;
    shader->set("pixel", 2.0f * float(scale(windowSize)) / glm::vec2(windowSize)); // the screen goes from -1 to 1, so 2 wide
    shader->use();
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, quadBuffer);
    glBindVertexArray(emptyVertexArray);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (const Group& group : groups) {
        glNamedBufferData(quadBuffer, group.quads.size() * sizeof(Quad), group.quads.data(), GL_STREAM_DRAW); // a new piece of memory each time
        glBindTextureUnit(0, group.texture ? group.texture : texture);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, GLsizei(group.quads.size()));
    }
    glDisable(GL_BLEND);
    groups.clear();
}
