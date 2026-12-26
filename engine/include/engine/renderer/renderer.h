#pragma once
#include "engine/renderer/camera.h"
#include "engine/renderer/mesh.h"
#include "engine/renderer/texture.h"
#include <glm/glm.hpp>
#include <memory>
#include <vector>

class Shader; // private to the engine

// Draws the world into a small picture, then enlarges it to fill the window.
class Renderer {
public:
    static constexpr int width = 480;
    static constexpr int height = 270;

    Renderer();
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void setCamera(const Camera& camera);

    // A 3D shape. The angle turns it around y, in radians: 0 faces the camera.
    void drawMesh(const Mesh& mesh, glm::vec3 position, float angle);

    // An upright image, standing with the middle of its bottom edge at position.
    void drawSprite(const Texture& texture, glm::vec3 position);

    // Flat ground around the middle of the world, with the image repeated over it.
    void drawGround(const Texture& texture, float sizeX, float sizeZ);

    // Application calls these around the scene's render.
    void begin();
    void end(int windowWidth, int windowHeight);

private:
    // A rectangle in the world: its top left corner and its two sides. Must match quad.vert.
    struct Quad {
        glm::vec3 corner; float unused = 0; // the graphics card wants groups of 4 floats
        glm::vec3 right;  float repeatX = 1;
        glm::vec3 down;   float repeatY = 1;
    };

    void draw(const Texture& texture, const Quad& quad);
    void flush();

    std::unique_ptr<Shader> quadShader; // sprites and ground
    std::unique_ptr<Shader> meshShader;
    unsigned int picture = 0;     // the small picture, a texture
    unsigned int depth = 0;       // how far away each of its pixels is
    unsigned int framebuffer = 0; // lets us draw into those two
    unsigned int quadBuffer = 0;
    unsigned int vertexArray = 0;
    unsigned int currentTexture = 0;
    std::vector<Quad> quads; // waiting to be drawn with currentTexture
};
