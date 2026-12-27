#pragma once
#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <vector>

class Shader; // private to the engine

// Draws flat boxes and text over the game. It works in UI pixels, counted from the top left corner.
// They are as big as the game's pixels without zoom, and zooming doesn't change them.
class Ui {
public:
    Ui();
    ~Ui();
    Ui(const Ui&) = delete;
    Ui& operator=(const Ui&) = delete;

    static int scale(glm::ivec2 windowSize); // how many window pixels one UI pixel covers
    static int textWidth(const std::string& text);
    static constexpr int lineHeight = 11;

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
