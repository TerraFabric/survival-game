#include "engine/renderer/renderer.h"
#include "shader.h"
#include <glad/glad.h>
#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>

Renderer::Renderer()
    : quadShader(std::make_unique<Shader>(SHADERS "quad.vert", SHADERS "quad.frag")),
      meshShader(std::make_unique<Shader>(SHADERS "mesh.vert", SHADERS "mesh.frag")) {
    glCreateTextures(GL_TEXTURE_2D, 1, &picture);
    glTextureStorage2D(picture, 1, GL_RGBA8, width, height);
    glCreateRenderbuffers(1, &depth);
    glNamedRenderbufferStorage(depth, GL_DEPTH_COMPONENT24, width, height);
    glCreateFramebuffers(1, &framebuffer);
    glNamedFramebufferTexture(framebuffer, GL_COLOR_ATTACHMENT0, picture, 0);
    glNamedFramebufferRenderbuffer(framebuffer, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);

    glCreateBuffers(1, &quadBuffer);
    glCreateVertexArrays(1, &vertexArray); // stays empty, but OpenGL refuses to draw without one
    glEnable(GL_DEPTH_TEST); // only draw a pixel if it is closer than what is already there
}

Renderer::~Renderer() {
    glDeleteFramebuffers(1, &framebuffer);
    glDeleteTextures(1, &picture);
    glDeleteRenderbuffers(1, &depth);
    glDeleteBuffers(1, &quadBuffer);
    glDeleteVertexArrays(1, &vertexArray);
}

void Renderer::begin() {
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer); // draw into the small picture
    glViewport(0, 0, width, height);
    glClearColor(0.10f, 0.16f, 0.24f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Renderer::setCamera(const Camera& camera) {
    flush(); // what is waiting belongs to the previous camera
    quadShader->set("camera", camera.matrix());
    meshShader->set("camera", camera.matrix());
}

void Renderer::drawMesh(const Mesh& mesh, glm::vec3 position, float angle) {
    glm::mat4 model = glm::translate(glm::mat4(1), Camera::snap(position));
    model = glm::rotate(model, angle, glm::vec3(0, 1, 0));
    meshShader->set("model", model);

    meshShader->use();
    glBindVertexArray(mesh.vertexArray);
    glDrawArrays(GL_TRIANGLES, 0, mesh.vertexCount);
}

void Renderer::drawSprite(const Texture& texture, glm::vec3 position) {
    // The tilted camera makes upright things look shorter, so make the sprite taller to
    // cancel that out. Then each pixel of the image covers exactly one pixel of the picture.
    float w = texture.width / Camera::pixelsPerUnit;
    float h = texture.height / Camera::pixelsPerUnit / glm::cos(Camera::pitch);
    float left = (texture.width / 2) / Camera::pixelsPerUnit; // whole pixels, also for odd widths

    Quad quad;
    quad.corner = Camera::snap(position) + glm::vec3(-left, h, 0);
    quad.right = {w, 0, 0};
    quad.down = {0, -h, 0};
    draw(texture, quad);
}

void Renderer::drawGround(const Texture& texture, float sizeX, float sizeZ) {
    Quad quad;
    quad.corner = {-sizeX / 2, 0, -sizeZ / 2};
    quad.right = {sizeX, 0, 0};
    quad.down = {0, 0, sizeZ};
    // Again one image pixel per picture pixel. The tilt makes the ground look shorter in z.
    quad.repeatX = sizeX * Camera::pixelsPerUnit / texture.width;
    quad.repeatY = sizeZ * Camera::pixelsPerUnit * glm::sin(Camera::pitch) / texture.height;
    draw(texture, quad);
}

void Renderer::draw(const Texture& texture, const Quad& quad) {
    if (texture.id != currentTexture) {
        flush(); // the waiting quads use another texture, so draw them first
        currentTexture = texture.id;
    }
    quads.push_back(quad);
}

// Sends the waiting quads to the graphics card and draws them all at once.
void Renderer::flush() {
    if (quads.empty()) return;
    glNamedBufferData(quadBuffer, quads.size() * sizeof(Quad), quads.data(), GL_STREAM_DRAW);

    quadShader->use();
    glBindVertexArray(vertexArray);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, quadBuffer);
    glBindTextureUnit(0, currentTexture);
    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, GLsizei(quads.size()));
    quads.clear();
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
