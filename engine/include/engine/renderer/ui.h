#pragma once
#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <vector>

class Shader; // private to the engine

// Draws flat boxes and text over the game. It works in UI pixels, counted from the top left corner.
// Zooming doesn't change them.
class Ui {
public:
    Ui();
    ~Ui();
    Ui(const Ui&) = delete;
    Ui& operator=(const Ui&) = delete;

    // The size of the whole interface: about this many UI pixels fit in the height of the window.
    // A higher number makes everything smaller. It goes in steps, because one UI pixel always covers
    // a whole number of window pixels: 540 makes that 2 on a screen of 1080, and 1080 makes it 1.
    static constexpr float pixelsInHeight = 540;
    static constexpr int leastWidth = 470; // UI pixels. In a narrow window the scale goes down until this fits

    static int scale(glm::ivec2 windowSize); // how many window pixels one UI pixel covers. Ask every frame, a resize changes it
    static glm::ivec2 size(glm::ivec2 windowSize) { return windowSize / scale(windowSize); } // of the window, in UI pixels
    static glm::ivec2 toUi(glm::vec2 windowPixel, glm::ivec2 windowSize) { return glm::ivec2(windowPixel) / scale(windowSize); }
    static int textWidth(const std::string& text);

    // What is drawn later is in front. In a color, the last number is how solid it is: 0 can't be seen.
    void box(glm::ivec2 position, glm::ivec2 size, glm::vec4 color);
    void text(glm::ivec2 position, const std::string& text, glm::vec4 color);

    void present(glm::ivec2 windowSize); // Renderer calls this, after the game is in the window

private:
    // A rectangle on the screen, and which part of the font image to put on it. Must match ui.vert.
    struct Quad {
        glm::vec2 position, size;
        glm::vec4 color;
        glm::vec2 fontPosition, fontSize;
    };
    std::vector<Quad> quads;

    std::unique_ptr<Shader> shader;
    unsigned int fontTexture = 0;
    unsigned int quadBuffer = 0;
    unsigned int emptyVertexArray = 0;
};
