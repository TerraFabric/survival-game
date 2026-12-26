#include "engine/gfx/device.h"
#include <glad/glad.h>
#include <cstdio>
#include <stdexcept>

namespace engine::gfx {
namespace {
void APIENTRY onMessage(GLenum, GLenum type, GLuint id, GLenum severity, GLsizei, const GLchar* text, const void*) {
    if (severity == GL_DEBUG_SEVERITY_NOTIFICATION) return; // chatter, such as where a buffer lives
    std::fprintf(stderr, "[OpenGL %s %u] %s\n", type == GL_DEBUG_TYPE_ERROR ? "error" : "message", id, text);
}
} // namespace

Device::Device(FunctionFinder find) {
    // Windows itself only exports OpenGL 1.1. Everything newer lives in the graphics
    // driver, and glad asks for each function's address by name.
    if (!gladLoadGLLoader(find) || !GLAD_GL_VERSION_4_5)
        throw std::runtime_error("the graphics driver does not offer OpenGL 4.5");

    GLint flags = 0;
    glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
    const bool debug = flags & GL_CONTEXT_FLAG_DEBUG_BIT;
    if (debug) {
        glEnable(GL_DEBUG_OUTPUT);
        // Report inside the faulty call, so a breakpoint in onMessage shows who made it.
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        glDebugMessageCallback(onMessage, nullptr);
    }

    auto text = [](GLenum name) { return std::string(reinterpret_cast<const char*>(glGetString(name))); };
    description_ = "OpenGL " + text(GL_VERSION) + " on " + text(GL_RENDERER) + (debug ? " (debug context)" : "");
}

void Device::clear(int width, int height, float r, float g, float b) {
    glViewport(0, 0, width, height);
    const GLfloat color[] = {r, g, b, 1.0f};
    glClearNamedFramebufferfv(0, GL_COLOR, 0, color); // 0 is the window
}

} // namespace engine::gfx
