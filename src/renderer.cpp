#include "renderer.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace {
GLuint compile(GLenum type, const std::string& file) {
    std::ifstream in(std::string(DEMO_SHADER_DIR "/") + file, std::ios::binary);
    std::stringstream text;
    text << in.rdbuf();
    std::string source = text.str();
    if (source.empty()) {
        std::fprintf(stderr, "cannot read shader %s/%s\n", DEMO_SHADER_DIR, file.c_str());
        return 0;
    }
    const char* src = source.c_str();
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetShaderInfoLog(shader, sizeof log, nullptr, log);
        std::fprintf(stderr, "%s:\n%s\n", file.c_str(), log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint link(const char* vert, const char* frag) {
    GLuint v = compile(GL_VERTEX_SHADER, vert), f = compile(GL_FRAGMENT_SHADER, frag);
    GLuint program = 0;
    if (v && f) {
        program = glCreateProgram();
        glAttachShader(program, v);
        glAttachShader(program, f);
        glLinkProgram(program);
        GLint ok = 0;
        glGetProgramiv(program, GL_LINK_STATUS, &ok);
        if (!ok) {
            char log[2048];
            glGetProgramInfoLog(program, sizeof log, nullptr, log);
            std::fprintf(stderr, "%s + %s:\n%s\n", vert, frag, log);
            glDeleteProgram(program);
            program = 0;
        }
    }
    if (v) glDeleteShader(v);
    if (f) glDeleteShader(f);
    return program;
}

GLint loc(GLuint program, const char* name) { return glGetUniformLocation(program, name); }

void bindTexture(int unit, GLenum target, GLuint id) {
    glActiveTexture(GL_TEXTURE0 + GLenum(unit));
    glBindTexture(target, id);
}

// The grade as a function; the LUT is this function sampled on a 16^3 grid.
// Artists usually make one by grading a screenshot next to a neutral LUT strip.
void gradeColor(float& r, float& g, float& b) {
    float luma = 0.3f * r + 0.59f * g + 0.11f * b;
    auto saturate = [&](float v) { return luma + (v - luma) * 0.94f; };
    r = saturate(r), g = saturate(g), b = saturate(b);
    auto contrast = [](float v) {
        v = std::clamp(v, 0.0f, 1.0f);
        return v + (v * v * (3 - 2 * v) - v) * 0.18f;
    };
    r = contrast(r), g = contrast(g), b = contrast(b);
    float shadow = (1 - luma) * (1 - luma), highlight = luma * luma;
    r += 0.06f * highlight - 0.004f * shadow; // blue-green shadows, cream highlights
    g += 0.03f * highlight + 0.014f * shadow;
    b += 0.040f * shadow - 0.04f * highlight;
}

GLuint makeLut() {
    constexpr int n = 16;
    std::vector<std::uint8_t> data;
    auto byte = [](float v) { return std::uint8_t(std::clamp(v, 0.0f, 1.0f) * 255 + 0.5f); };
    for (int b = 0; b < n; ++b)
        for (int g = 0; g < n; ++g)
            for (int r = 0; r < n; ++r) {
                float c[3] = {float(r) / (n - 1), float(g) / (n - 1), float(b) / (n - 1)};
                gradeColor(c[0], c[1], c[2]);
                for (float v : c) data.push_back(byte(v));
                data.push_back(255);
            }
    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_3D, id);
    glTexImage3D(GL_TEXTURE_3D, 0, GL_RGBA8, n, n, n, 0, GL_RGBA, GL_UNSIGNED_BYTE, data.data());
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    return id;
}
} // namespace

Texture uploadTexture(const Canvas& canvas) {
    Texture t{0, canvas.w, canvas.h};
    glGenTextures(1, &t.id);
    glBindTexture(GL_TEXTURE_2D, t.id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, t.w, t.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, canvas.px.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return t;
}

bool Renderer::init() {
    glGenVertexArrays(1, &emptyVao_);
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    const int sizes[] = {2, 2, 4, 3}; // must match struct Vertex and sprite.vert
    std::size_t offset = 0;
    for (GLuint i = 0; i < 4; ++i) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, sizes[i], GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offset));
        offset += std::size_t(sizes[i]) * sizeof(float);
    }
    lut_ = makeLut();
    resize(light_, kViewW / 4, kViewH / 4, GL_RGBA16F, GL_LINEAR); // float: light can exceed 1
    return loadShaders();
}

bool Renderer::loadShaders() {
    GLuint fresh[] = {link("sprite.vert", "sprite.frag"), link("fullscreen.vert", "light.frag"),
                      link("fullscreen.vert", "composite.frag"), link("fullscreen.vert", "grade.frag")};
    GLuint* current[] = {&sprite_, &lightProgram_, &composite_, &grade_};
    bool ok = true;
    for (int i = 0; i < 4; ++i) {
        if (!fresh[i]) { ok = false; continue; }
        if (*current[i]) glDeleteProgram(*current[i]);
        *current[i] = fresh[i];
    }
    return ok;
}

void Renderer::resize(Target& t, int w, int h, GLint format, GLint filter) {
    if (t.w == w && t.h == h) return;
    if (t.fbo) {
        glDeleteFramebuffers(1, &t.fbo);
        glDeleteTextures(1, &t.texture);
    }
    t.w = w, t.h = h;
    glGenTextures(1, &t.texture);
    glBindTexture(GL_TEXTURE_2D, t.texture);
    glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &t.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, t.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.texture, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::fprintf(stderr, "framebuffer %dx%d is incomplete\n", w, h);
}

void Renderer::bind(const Target& t) {
    glBindFramebuffer(GL_FRAMEBUFFER, t.fbo);
    glViewport(0, 0, t.w, t.h);
}

// TECHNIQUE 1: everything is drawn into a small framebuffer. scale is 1 for the
// real look; the demo passes the window scale when low-res is switched off.
void Renderer::beginScene(int scale, float time) {
    for (Target* t : {&scene_, &lit_, &final_}) resize(*t, kViewW * scale, kViewH * scale, GL_RGBA8, GL_NEAREST);
    time_ = time;
    bind(scene_);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);
}

void Renderer::draw(const Texture& texture, const std::vector<Vertex>& vertices, bool shadows) {
    if (vertices.empty()) return;
    glUseProgram(sprite_);
    glUniform2f(loc(sprite_, "uView"), float(kViewW), float(kViewH));
    glUniform1f(loc(sprite_, "uTime"), time_);
    glUniform1i(loc(sprite_, "uTexture"), 0);
    glUniform1i(loc(sprite_, "uShadowPass"), shadows ? 1 : 0);
    bindTexture(0, GL_TEXTURE_2D, texture.id);
    if (shadows) {
        glEnable(GL_BLEND);
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE); // keep the fog channel
    }
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(vertices.size() * sizeof(Vertex)), vertices.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, GLsizei(vertices.size()));
    glDisable(GL_BLEND);
}

void Renderer::finish(const Toggles& toggles, const LightInfo& light) {
    glBindVertexArray(emptyVao_);

    bind(light_);
    glUseProgram(lightProgram_);
    glUniform2f(loc(lightProgram_, "uCamera"), light.camera.x, light.camera.y);
    glUniform2f(loc(lightProgram_, "uView"), float(kViewW), float(kViewH));
    glUniform1f(loc(lightProgram_, "uTime"), light.time);
    glUniform4fv(loc(lightProgram_, "uSun"), 4, &light.sun[0][0]);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    bind(lit_);
    glUseProgram(composite_);
    glUniform1i(loc(composite_, "uScene"), 0);
    glUniform1i(loc(composite_, "uLight"), 1);
    glUniform1i(loc(composite_, "uEnabled"), toggles.light);
    bindTexture(1, GL_TEXTURE_2D, light_.texture);
    bindTexture(0, GL_TEXTURE_2D, scene_.texture);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    bind(final_);
    glUseProgram(grade_);
    glUniform1i(loc(grade_, "uScene"), 0);
    glUniform1i(loc(grade_, "uLut"), 1);
    glUniform1i(loc(grade_, "uEnabled"), toggles.grade);
    bindTexture(1, GL_TEXTURE_3D, lut_);
    bindTexture(0, GL_TEXTURE_2D, lit_.texture);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

void Renderer::present(int windowW, int windowH) {
    int scale = std::max(1, std::min(windowW / kViewW, windowH / kViewH));
    int w = kViewW * scale, h = kViewH * scale, x = (windowW - w) / 2, y = (windowH - h) / 2;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, final_.fbo);
    glBlitFramebuffer(0, 0, final_.w, final_.h, x, y, x + w, y + h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
}

bool Renderer::screenshot(const char* path, int scale) {
    Target out;
    resize(out, kViewW * scale, kViewH * scale, GL_RGBA8, GL_NEAREST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, final_.fbo);
    glBlitFramebuffer(0, 0, final_.w, final_.h, 0, 0, out.w, out.h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, out.fbo);
    std::vector<std::uint8_t> px(std::size_t(out.w) * out.h * 4);
    glReadPixels(0, 0, out.w, out.h, GL_BGRA_EXT, GL_UNSIGNED_BYTE, px.data());
    glDeleteFramebuffers(1, &out.fbo);
    glDeleteTextures(1, &out.texture);

    BITMAPFILEHEADER fh = {};
    BITMAPINFOHEADER ih = {};
    ih.biSize = sizeof ih;
    ih.biWidth = out.w, ih.biHeight = out.h; // positive height: bottom row first, like OpenGL
    ih.biPlanes = 1, ih.biBitCount = 32;
    fh.bfType = 0x4D42;
    fh.bfOffBits = sizeof fh + sizeof ih;
    fh.bfSize = DWORD(fh.bfOffBits + px.size());
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<char*>(&fh), sizeof fh);
    file.write(reinterpret_cast<char*>(&ih), sizeof ih);
    file.write(reinterpret_cast<char*>(px.data()), std::streamsize(px.size()));
    return bool(file);
}
