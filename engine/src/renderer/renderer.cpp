#include "engine/renderer/renderer.h"
#include "shader.h"
#include <glad/glad.h>
#include <algorithm>
#include <cmath>

Renderer::Renderer() : shader(std::make_unique<Shader>(SHADERS "sprite.vert", SHADERS "sprite.frag")) {
    shader->set("pictureSize", width, height);

    glCreateTextures(GL_TEXTURE_2D, 1, &picture);
    glTextureStorage2D(picture, 1, GL_RGBA8, width, height);
    glCreateFramebuffers(1, &framebuffer);
    glNamedFramebufferTexture(framebuffer, GL_COLOR_ATTACHMENT0, picture, 0);

    glCreateBuffers(1, &spriteBuffer);
    glCreateVertexArrays(1, &vertexArray); // stays empty, but OpenGL refuses to draw without one
    glEnable(GL_BLEND); // lets transparent pixels show what is behind them
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

Renderer::~Renderer() {
    glDeleteFramebuffers(1, &framebuffer);
    glDeleteTextures(1, &picture);
    glDeleteBuffers(1, &spriteBuffer);
    glDeleteVertexArrays(1, &vertexArray);
}

void Renderer::begin() {
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer); // draw into the small picture
    glViewport(0, 0, width, height);
    glClearColor(0.10f, 0.16f, 0.24f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

void Renderer::drawSprite(const Texture& texture, float x, float y) {
    if (texture.id != currentTexture) {
        flush(); // the waiting sprites use another texture, so draw them first
        currentTexture = texture.id;
    }
    // Whole pixels only, or sprites shimmer when they move.
    sprites.push_back({std::round(x), std::round(y), float(texture.width), float(texture.height)});
}

void Renderer::end(int windowWidth, int windowHeight) {
    flush();

    // Enlarge by a whole number, so every pixel becomes a square of the same size.
    int scale = std::max(1, std::min(windowWidth / width, windowHeight / height));
    int w = width * scale, h = height * scale;
    int x = (windowWidth - w) / 2, y = (windowHeight - h) / 2;

    glBindFramebuffer(GL_FRAMEBUFFER, 0); // 0 is the window
    glClearColor(0, 0, 0, 1);             // black borders where the picture doesn't fit exactly
    glClear(GL_COLOR_BUFFER_BIT);
    glBlitNamedFramebuffer(framebuffer, 0, 0, 0, width, height, x, y, x + w, y + h,
                           GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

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
