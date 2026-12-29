#include "engine/renderer/diorama.h"
#include "engine/renderer/camera.h"
#include "shader.h"
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>

static const float viewAngle = glm::radians(40.0f); // from the bottom to the top of the picture

static Camera cameraOf(const DioramaView& view) {
    Camera camera;
    camera.pitch = view.pitch;
    camera.yaw = view.yaw;
    return camera;
}
static float farAway(const DioramaView& view) { return view.unitsPerPixel * view.size.y / 2 / glm::tan(viewAngle / 2); }

glm::mat4 DioramaView::matrix() const {
    const float far = farAway(*this);
    const glm::mat4 toCamera = glm::lookAt(cameraOf(*this).back() * far, glm::vec3(0), glm::vec3(0, 1, 0));
    return glm::perspective(viewAngle, float(size.x) / size.y, far * 0.1f, far * 5) * toCamera;
}

glm::vec3 DioramaView::groundAt(glm::vec2 pixel) const {
    const Camera camera = cameraOf(*this);
    const glm::vec3 from = camera.back() * farAway(*this);
    const glm::vec2 offset = (pixel - glm::vec2(size) / 2.0f) * unitsPerPixel; // on an upright picture through the target
    const glm::vec3 way = camera.right() * offset.x - glm::cross(camera.back(), camera.right()) * offset.y - from;
    return target + from - way * (from.y / way.y);
}

glm::vec2 DioramaView::pixelOf(glm::vec3 position) const {
    const glm::vec4 seen = matrix() * glm::vec4(position - target, 1);
    return (glm::vec2(seen.x, -seen.y) / seen.w * 0.5f + 0.5f) * glm::vec2(size);
}

Diorama::Diorama() : shader(std::make_unique<Shader>("diorama.vert", "diorama.frag")) {
    Image pixel(1, 1);
    pixel.pixels[0] = glm::u8vec4(255);
    white = std::make_unique<Texture>(pixel);
    glCreateFramebuffers(1, &framebuffer);
    glCreateSamplers(1, &smooth);
    glSamplerParameteri(smooth, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glSamplerParameteri(smooth, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glSamplerParameteri(smooth, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glSamplerParameteri(smooth, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

Diorama::~Diorama() {
    glDeleteSamplers(1, &smooth);
    glDeleteFramebuffers(1, &framebuffer);
    glDeleteTextures(1, &depth);
}

void Diorama::begin(const DioramaView& newView, glm::vec3 background) {
    view = newView;
    if (!picture || picture->width != view.size.x || picture->height != view.size.y) {
        picture = std::make_unique<Texture>(Image(view.size.x, view.size.y));
        glDeleteTextures(1, &depth);
        glCreateTextures(GL_TEXTURE_2D, 1, &depth);
        glTextureStorage2D(depth, 1, GL_DEPTH_COMPONENT32F, view.size.x, view.size.y);
        glNamedFramebufferTexture(framebuffer, GL_COLOR_ATTACHMENT0, picture->id, 0);
        glNamedFramebufferTexture(framebuffer, GL_DEPTH_ATTACHMENT, depth, 0);
    }
    const glm::vec4 color(background, 1);
    const float furthest = 1;
    glClearNamedFramebufferfv(framebuffer, GL_COLOR, 0, &color.x);
    glClearNamedFramebufferfv(framebuffer, GL_DEPTH, 0, &furthest);

    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glViewport(0, 0, view.size.x, view.size.y);
    glBindSampler(0, smooth);
    glEnable(GL_CULL_FACE); // or the back of a house can show through the edge of its roof
    glFrontFace(GL_CW);     // because of the upside down below
    // The first row of a picture is its top, but the graphics card starts at the bottom. So it is drawn upside down.
    shader->set("camera", glm::scale(glm::mat4(1), glm::vec3(1, -1, 1)) * view.matrix());
}

void Diorama::draw(const Mesh& mesh, glm::vec3 position, const Texture* texture) {
    shader->set("place", position - view.target);
    shader->use();
    glBindTextureUnit(0, texture ? texture->id : white->id);
    glBindVertexArray(mesh.vertexArray);
    for (const Surface& surface : mesh.surfaces) glDrawArrays(GL_TRIANGLES, surface.firstVertex, surface.vertexCount);
}

const Texture& Diorama::end() {
    glBindSampler(0, 0);
    glFrontFace(GL_CCW); // back to normal
    glDisable(GL_CULL_FACE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return *picture;
}
