#include "engine/renderer.h"
#include "shader.h"
#include <glad/glad.h>

// Runs 4 times per sprite, once for each corner.
static const char* vertexCode = R"(
#version 450 core
struct Sprite { vec2 position; vec2 size; };
layout(std430, binding = 0) readonly buffer Sprites { Sprite sprites[]; };
uniform vec2 windowSize;
out vec2 uv;

void main() {
    Sprite sprite = sprites[gl_InstanceID];
    uv = vec2(gl_VertexID % 2, gl_VertexID / 2); // (0,0) (1,0) (0,1) (1,1)
    vec2 pixel = sprite.position + uv * sprite.size;

    // OpenGL wants -1 to 1 with y pointing up. We use pixels with y pointing down.
    vec2 place = pixel / windowSize * 2.0 - 1.0;
    gl_Position = vec4(place.x, -place.y, 0.0, 1.0);
}
)";

// Runs once for each pixel the sprite covers.
static const char* fragmentCode = R"(
#version 450 core
layout(binding = 0) uniform sampler2D image;
in vec2 uv;
out vec4 color;

void main() {
    color = texture(image, uv);
}
)";

Renderer::Renderer() : shader(std::make_unique<Shader>(vertexCode, fragmentCode)) {
    glCreateBuffers(1, &spriteBuffer);
    glCreateVertexArrays(1, &vertexArray); // stays empty, but OpenGL refuses to draw without one
    glEnable(GL_BLEND); // lets transparent pixels show what is behind them
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

Renderer::~Renderer() {
    glDeleteBuffers(1, &spriteBuffer);
    glDeleteVertexArrays(1, &vertexArray);
}

void Renderer::begin(int windowWidth, int windowHeight) {
    glViewport(0, 0, windowWidth, windowHeight);
    glClearColor(0.10f, 0.16f, 0.24f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    shader->set("windowSize", float(windowWidth), float(windowHeight));
}

void Renderer::drawSprite(const Texture& texture, float x, float y, float width, float height) {
    if (texture.id != currentTexture) {
        flush(); // the waiting sprites use another texture, so draw them first
        currentTexture = texture.id;
    }
    sprites.push_back({x, y, width, height});
}

void Renderer::end() { flush(); }

// Sends the waiting sprites to the graphics card and draws them all at once.
void Renderer::flush() {
    if (sprites.empty()) return;
    glNamedBufferData(spriteBuffer, sprites.size() * sizeof(Sprite), sprites.data(), GL_STREAM_DRAW);

    shader->use();
    glBindVertexArray(vertexArray);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, spriteBuffer);
    glBindTextureUnit(0, currentTexture);
    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, GLsizei(sprites.size()));
    sprites.clear();
}
