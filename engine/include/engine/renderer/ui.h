#pragma once
#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <vector>

class Shader; // private to the engine
class Texture;
struct Image;

// Draws flat boxes, pictures and text over the game. It works in UI pixels, counted from the top left corner.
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
    static constexpr int leastWidth = 600, leastHeight = 355; // UI pixels. In a small window the scale goes down until this fits
    inline static int extraScale = 0; // what the player chose: window pixels more or less for each UI pixel

    static int scale(glm::ivec2 windowSize); // how many window pixels one UI pixel covers. Ask every frame, a resize changes it
    static glm::ivec2 size(glm::ivec2 windowSize) { return windowSize / scale(windowSize); } // of the window, in UI pixels
    static glm::ivec2 toUi(glm::vec2 windowPixel, glm::ivec2 windowSize) { return glm::ivec2(windowPixel) / scale(windowSize); }
    static int textWidth(const std::string& text);

    // One image with all pictures of the interface. Call it once, before drawing any of them.
    void useArt(const Image& image);

    // What is drawn later is in front. In a color, the last number is how solid it is: 0 can't be seen.
    void box(glm::ivec2 position, glm::ivec2 size, glm::vec4 color);
    void text(glm::ivec2 position, const std::string& text, glm::vec4 color); // in a small font that needs no art
    // Part of the art: from this pixel, and this many. The tint is multiplied with its colors, so white changes nothing.
    // A negative number in artSize goes to the left or up from there, which mirrors it.
    void picture(glm::ivec2 position, glm::ivec2 size, glm::ivec2 artPosition, glm::ivec2 artSize, glm::vec4 tint = glm::vec4(1));

    // A picture that is not part of the art, such as a map. Each of its pixels covers this many UI pixels to both sides.
    // The texture has to exist until the frame is on the screen.
    void picture(glm::ivec2 position, const Texture& texture, int pixelSize = 1);

    // Everything that is drawn after this gets narrower towards the vertical line at x, like a page that turns around it.
    // A part of 1 is the normal width, and 0 is seen from its side.
    void fold(float x, float part) { foldX = x, foldPart = part; }

    // Everything that is drawn after this is multiplied with it, such as paper at night. White changes nothing.
    void setLight(glm::vec3 color) { light = color; }

    void present(glm::ivec2 windowSize); // Renderer calls this, after the game is in the window

private:
    // A rectangle on the screen, and which part of the image to put on it. Must match ui.vert.
    struct Quad {
        glm::vec2 position, size;
        glm::vec4 color;
        glm::vec2 imagePosition, imageSize;
    };
    // Quads that come after each other and use the same image. Each group is one draw call.
    struct Group {
        unsigned int texture; // 0 for the art
        std::vector<Quad> quads;
    };
    void add(Quad quad, unsigned int image = 0);
    std::vector<Group> groups;
    glm::vec3 light{1};
    float foldX = 0, foldPart = 1;

    std::unique_ptr<Shader> shader;
    // The art, and the small font below it. One image for almost everything, so that is one draw call.
    unsigned int texture = 0;
    int fontStart = 0; // the row where the font begins
    unsigned int quadBuffer = 0;
    unsigned int emptyVertexArray = 0;
};
