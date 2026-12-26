#pragma once
#include "gl_api.h"
#include "paint.h"
#include <string>
#include <vector>

constexpr int kViewW = 480; // the low-res picture the whole game is drawn into
constexpr int kViewH = 270;

struct Rect { int x = 0, y = 0, w = 0, h = 0; };
struct Tint { float r = 1, g = 1, b = 1, a = 1; };

struct Vertex {
    Vec2 pos, uv;
    Tint tint;
    float sway = 0, phase = 0, fog = 0;
};

struct Texture { GLuint id = 0; int w = 0, h = 0; };
Texture uploadTexture(const Canvas& canvas);

struct Toggles {
    bool lowRes = true, parallax = true, ySort = true, light = true, motion = true, grade = true;
};

struct LightInfo {
    Vec2 camera;
    float time = 0;
    float sun[4][4] = {};
};

// Frame order: beginScene, draw..., finish, present.
class Renderer {
public:
    bool init();
    bool loadShaders(); // keeps the old programs when a shader does not compile

    void beginScene(int scale, float time);
    void draw(const Texture& texture, const std::vector<Vertex>& vertices, bool shadows = false);
    void finish(const Toggles& toggles, const LightInfo& light);
    void present(int windowW, int windowH);           // whole-number upscale to the window
    bool screenshot(const char* path, int scale);     // the same picture as a BMP file

private:
    struct Target { GLuint fbo = 0, texture = 0; int w = 0, h = 0; };
    static void resize(Target& t, int w, int h, GLint format, GLint filter);
    static void bind(const Target& t);

    Target scene_, light_, lit_, final_;
    GLuint sprite_ = 0, lightProgram_ = 0, composite_ = 0, grade_ = 0;
    GLuint vao_ = 0, vbo_ = 0, emptyVao_ = 0, lut_ = 0;
    float time_ = 0;
};
