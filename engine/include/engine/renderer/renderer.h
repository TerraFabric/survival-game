#pragma once
#include "engine/renderer/texture.h"
#include <memory>
#include <vector>

class Shader; // private to the engine

// Draws sprites into a small picture, then enlarges it to fill the window.
// Positions are in pixels of the small picture, from its top left corner.
class Renderer {
public:
    static constexpr int width = 480;
    static constexpr int height = 270;

    Renderer();
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Later sprites cover earlier ones.
    void drawSprite(const Texture& texture, float x, float y);

    // Application calls these around Game::render.
    void begin();
    void end(int windowWidth, int windowHeight);

private:
    struct Sprite { float x, y, width, height; }; // must match sprite.vert

    void flush();

    std::unique_ptr<Shader> shader;
    unsigned int picture = 0;     // the small picture, a texture
    unsigned int framebuffer = 0; // lets us draw into that texture
    unsigned int spriteBuffer = 0;
    unsigned int vertexArray = 0;
    unsigned int currentTexture = 0;
    std::vector<Sprite> sprites; // waiting to be drawn with currentTexture
};
