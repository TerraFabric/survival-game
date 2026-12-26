#pragma once
#include "engine/texture.h"
#include <memory>
#include <vector>

class Shader; // private to the engine

// Draws sprites. Positions are in pixels from the top left corner of the window.
class Renderer {
public:
    Renderer();
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Later sprites cover earlier ones. Sprites that share a texture and are drawn
    // one after another cost a single draw call, however many there are.
    void drawSprite(const Texture& texture, float x, float y, float width, float height);

    // Application calls these around Game::render.
    void begin(int windowWidth, int windowHeight);
    void end();

private:
    struct Sprite { float x, y, width, height; }; // must match the vertex shader

    void flush();

    std::unique_ptr<Shader> shader;
    unsigned int spriteBuffer = 0;
    unsigned int vertexArray = 0;
    unsigned int currentTexture = 0;
    std::vector<Sprite> sprites; // waiting to be drawn with currentTexture
};
