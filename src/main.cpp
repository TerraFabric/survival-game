#include "art.h"
#include "platform_win32.h"
#include "renderer.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {
// One sprite to draw this frame. x, y is the middle of its bottom edge, in world pixels.
struct Sprite {
    Rect rect;
    float x = 0, y = 0;
    float sortY = 0;
    float sway = 0;
    float fog = 0;
    float scale = 1;
    float angle = 0; // turns around (x, y - lift) when spin is set
    float lift = 0;
    bool spin = false, flip = false;
    Tint tint;
};

struct Particle {
    float x, y, z, vx, vy, vz, life;
    int size;
    Tint tint;
};

Tint tint(Color c) { return {c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, 1}; }

const Vec2 kStart{455, 246};
const Vec2 kScarecrow{486, 250};
const Vec2 kWindmill{400, 194};

// Near things have no fog; it builds up towards the ridge.
float fogAt(float y) { return 0.42f * std::clamp((kRidge + 34 - y) / 44, 0.0f, 1.0f); }

class Demo {
public:
    Toggles on;

    Demo(const Art& art) : art_(art), rng_(99) {
        placeProps();
        camera_ = target();
    }

    void teleport(Vec2 p) { player_ = p; camera_ = target(); }

    void update(const Input& in, float dt) {
        time_ += dt;
        if (on.motion) windTime_ += dt;

        // Player.
        Vec2 move;
        move.x = float(in.down['D'] || in.down[VK_RIGHT]) - float(in.down['A'] || in.down[VK_LEFT]);
        move.y = float(in.down['S'] || in.down[VK_DOWN]) - float(in.down['W'] || in.down[VK_UP]);
        float len = std::sqrt(move.x * move.x + move.y * move.y);
        moving_ = len > 0;
        if (moving_) {
            float speed = in.down[VK_SHIFT] ? 120.0f : 62.0f;
            player_.x += move.x / len * speed * dt;
            player_.y += move.y / len * speed * 0.7f * dt; // the ground is seen at an angle
            if (move.x != 0) facing_ = move.x;
            int before = int(walk_);
            walk_ += dt * speed / 7.5f;
            if (int(walk_) != before && int(walk_) % 2 == 0) burst(player_, 3, {hex(0x9C8064), hex(0x7E674E)}, 14, 12, 0);
        } else {
            walk_ = 0;
        }
        player_.x = std::clamp(player_.x, 12.0f, float(kWorldW) - 12);
        player_.y = std::clamp(player_.y, kRidge + 6, 366.0f);
        pushOut(kWindmill.x, kWindmill.y - 8, 27, 9);
        pushOut(kScarecrow.x, kScarecrow.y, 7, 4);

        // Attack.
        swing_ = std::max(0.0f, swing_ - dt);
        shake_ = std::max(0.0f, shake_ - dt);
        if ((in.pressed[VK_SPACE] || in.pressed['J']) && swing_ <= 0) {
            swing_ = kSwing;
            Vec2 reach{player_.x + facing_ * 16, player_.y};
            if (std::abs(reach.x - kScarecrow.x) < 18 && std::abs(reach.y - kScarecrow.y) < 12) {
                shake_ = 0.45f;
                burst(kScarecrow, 34, {hex(0xA3222B), hex(0x7A1622), hex(0xC43A36), hex(0xD9B45E)}, 62, 60, 17);
            }
        }

        // TECHNIQUE 5: particles are single pixels with gravity.
        for (Particle& p : particles_) {
            p.life -= dt;
            if (p.z > 0 || p.vz > 0) {
                p.vz -= 190 * dt;
                p.x += p.vx * dt, p.y += p.vy * dt, p.z += p.vz * dt;
                if (p.z <= 0) p.z = 0, p.vz = 0;
            }
        }
        std::erase_if(particles_, [](const Particle& p) { return p.life <= 0; });

        // Camera eases towards the player.
        Vec2 goal = target();
        float ease = 1 - std::exp(-6 * dt);
        camera_.x += (goal.x - camera_.x) * ease;
        camera_.y += (goal.y - camera_.y) * ease;
    }

    void render(Renderer& r, int windowScale) {
        r.beginScene(on.lowRes ? 1 : windowScale, windTime_);
        cam_ = {snap(camera_.x), snap(camera_.y)};

        // TECHNIQUE 2: far layer (moves less than the camera), then the ground (moves with it).
        verts_.clear();
        layerStrips(layerCamera(0.5f), 270, [](float) { return 0.30f; });
        r.draw(art_.farField, verts_);
        verts_.clear();
        layerStrips(cam_, kWorldH, fogAt);
        r.draw(art_.ground, verts_);

        // Everything standing on the ground.
        sprites_ = props_;
        addMovingSprites();
        // TECHNIQUE 3: sort by the y of the feet, so lower on screen means in front.
        if (on.ySort)
            std::stable_sort(sprites_.begin(), sprites_.end(),
                             [](const Sprite& a, const Sprite& b) { return a.sortY < b.sortY; });

        verts_.clear();
        for (const Sprite& s : shadows_) push(s, cam_);
        shadow(player_.x, player_.y, 0.4f, 0.4f);
        r.draw(art_.atlas, verts_, true);

        verts_.clear();
        for (const Sprite& s : sprites_) push(s, cam_);
        addPollen();
        // TECHNIQUE 2 again: foreground bushes move faster than the camera.
        Vec2 nearCam = layerCamera(1.35f);
        // They grow from below the screen, so never lift them far enough to show their feet.
        nearCam.y = std::min(nearCam.y, std::floor(kStart.y) - 172 + 30);
        for (Sprite s : foreground_) {
            s.tint.a = coverAlpha(s, nearCam);
            push(s, nearCam);
        }
        r.draw(art_.atlas, verts_);

        LightInfo light;
        light.camera = cam_;
        light.time = on.motion ? time_ : 0;
        const float sun[4][4] = {{470, 262, 215, 74}, {130, 330, 170, 60}, {800, 250, 160, 62}, {1040, 300, 140, 70}};
        std::memcpy(light.sun, sun, sizeof sun);
        r.finish(on, light);
    }

private:
    static constexpr float kSwing = 0.26f;

    // Snap to whole low-res pixels, or sprites shimmer against each other as the camera moves.
    float snap(float v) const { return on.lowRes ? std::floor(v + 0.5f) : v; }

    Vec2 target() const {
        return {std::clamp(player_.x - kViewW / 2, 0.0f, float(kWorldW - kViewW)),
                std::clamp(player_.y - 172, 40.0f, float(kWorldH - kViewH))};
    }

    // Layers line up at the start position and drift apart as the camera leaves it.
    Vec2 layerCamera(float speed) const {
        if (!on.parallax) speed = 1;
        const float homeX = kStart.x - kViewW / 2, homeY = kStart.y - 172;
        return {snap(homeX + (camera_.x - homeX) * speed), snap(homeY + (camera_.y - homeY) * speed)};
    }

    // Foreground bushes dissolve when the player walks behind them.
    float coverAlpha(const Sprite& s, Vec2 cam) const {
        float dx = (s.x - cam.x) - (player_.x - cam_.x);
        float dy = (s.y - float(s.rect.h) / 2 - cam.y) - (player_.y - 13 - cam_.y);
        dx /= float(s.rect.w) / 2 + 8, dy /= float(s.rect.h) / 2 + 10;
        return 0.35f + 0.65f * smoothstep(0.80f, 1.05f, std::sqrt(dx * dx + dy * dy));
    }

    void pushOut(float cx, float cy, float rx, float ry) {
        float dx = (player_.x - cx) / rx, dy = (player_.y - cy) / ry, d = std::sqrt(dx * dx + dy * dy);
        if (d >= 1 || d < 0.001f) return;
        player_.x = cx + dx / d * rx;
        player_.y = cy + dy / d * ry;
    }

    void burst(Vec2 at, int count, std::initializer_list<Color> colors, float speed, float up, float height) {
        for (int i = 0; i < count && on.motion; ++i) {
            Color c = *(colors.begin() + rng_.integer(0, int(colors.size()) - 1));
            particles_.push_back({at.x + rng_.range(-3, 3), at.y + rng_.range(-1, 2), height + rng_.range(0, 4),
                                  rng_.range(-1, 1) * speed, rng_.range(-0.3f, 0.3f) * speed,
                                  rng_.range(0.3f, 1.2f) * up, rng_.range(0.4f, height > 0 ? 4.0f : 0.7f),
                                  rng_.unit() < 0.25f ? 2 : 1, tint(c)});
        }
    }

    void shadow(float x, float y, float scale, float strength) {
        Sprite s;
        s.rect = art_.blob;
        s.x = x, s.y = y + 8 * scale;
        s.scale = scale;
        s.tint = {0.08f, 0.13f, 0.22f, strength};
        push(s, cam_);
    }

    void prop(const Rect& rect, float x, float y, float sway, bool flip = false) {
        Sprite s;
        s.rect = rect;
        s.x = std::floor(x), s.y = std::floor(y), s.sortY = y;
        s.sway = sway;
        s.fog = fogAt(y);
        s.flip = flip;
        props_.push_back(s);
    }

    void propShadow(float x, float y, float scale) {
        Sprite s;
        s.rect = art_.blob;
        s.x = x, s.y = y + 5 * scale;
        s.scale = scale;
        s.tint = {0.08f, 0.13f, 0.22f, 0.42f};
        shadows_.push_back(s);
    }

    void placeProps() {
        Rng rng(31);
        for (int i = 0; i < 1500; ++i) {
            float x = rng.range(0, float(kWorldW)), y = rng.range(kRidge, float(kWorldH) + 6);
            if (pathDistance(x, y) < 1.15f) continue;
            int shade = std::min(4, int(grassShade(x, y) * 5));
            prop(art_.grass[shade][std::size_t(rng.integer(0, 4))], x, y, 1.6f);
        }
        for (int i = 0; i < 90; ++i) {
            float cx = rng.range(0, float(kWorldW)), cy = rng.range(kRidge + 4, float(kWorldH));
            const Rect& kind = art_.flowers[std::size_t(rng.integer(0, 4))];
            for (int k = rng.integer(2, 7); k > 0; --k) {
                float x = cx + rng.range(-22, 22), y = std::max(cy + rng.range(-9, 9), kRidge);
                if (pathDistance(x, y) > 1.2f) prop(kind, x, y, 1.8f);
            }
        }
        for (float x = -10; x < kWorldW; x += rng.range(20, 58))
            prop(art_.ridgeBushes[std::size_t(rng.integer(0, 3))], x, kRidge + rng.range(0, 7), 1.0f, rng.unit() < 0.5f);

        const Vec2 bushes[] = {{352, 270}, {402, 347}, {522, 306}, {560, 292}, {60, 262}, {150, 236}, {240, 356},
                               {690, 300}, {770, 330}, {742, 200}, {880, 268}, {980, 214}, {1050, 330}, {20, 370}};
        int n = 0;
        for (Vec2 b : bushes) {
            prop(art_.bushes[std::size_t(n % 5)], b.x, b.y, 1.2f, n % 2 == 1);
            propShadow(b.x + 3, b.y - 3, 0.95f);
            ++n;
        }
        for (Vec2 p : {Vec2{606, 330}, Vec2{284, 236}, Vec2{905, 340}}) {
            prop(art_.rock, p.x, p.y, 0);
            propShadow(p.x, p.y, 0.45f);
        }
        for (int i = 0; i < 6; ++i) prop(art_.post, 410 + float(i) * 44, 377 + float(i % 2), 0);

        prop(art_.tree, 300, kRidge + 6, 2.0f);
        props_.back().fog = 0.10f;
        prop(art_.tree, 860, kRidge + 5, 2.0f, true);
        props_.back().fog = 0.16f;
        prop(art_.tower, kWindmill.x, kWindmill.y, 0);
        props_.back().fog = 0.12f;
        propShadow(kWindmill.x + 6, kWindmill.y - 3, 1.5f);
        propShadow(kScarecrow.x, kScarecrow.y, 0.5f);

        // Positions as seen from the start camera; parallax moves them from there.
        auto inFront = [&](int kind, float x, float y, bool flip) {
            Sprite s;
            s.rect = art_.foreground[std::size_t(kind)];
            s.x = x, s.y = y;
            s.sway = 2.5f;
            s.flip = flip;
            foreground_.push_back(s);
        };
        inFront(0, 690, 385, false);
        inFront(1, 560, 398, false);
        inFront(1, 268, 402, true);
        inFront(2, 30, 400, false);
        inFront(1, -130, 396, false);
        inFront(2, 930, 400, true);
        inFront(1, 1090, 396, false);
        inFront(0, 1290, 390, true);
    }

    void addMovingSprites() {
        Sprite wheel;
        wheel.rect = art_.wheel;
        wheel.x = kWindmill.x - 1, wheel.y = kWindmill.y, wheel.sortY = kWindmill.y + 0.1f;
        wheel.lift = 92;
        wheel.scale = 1 / 3.0f;
        wheel.spin = true;
        wheel.angle = windTime_ * 0.55f;
        wheel.fog = 0.05f;
        wheel.tint = {1.25f, 1.1f, 1.0f, 1}; // painted metal catches the sun
        sprites_.push_back(wheel);

        Sprite crow;
        crow.rect = art_.scarecrow;
        crow.x = kScarecrow.x + (shake_ > 0 && on.motion ? std::sin(time_ * 70) * 5 * shake_ : 0);
        crow.y = crow.sortY = kScarecrow.y;
        crow.sway = 0.5f;
        if (shake_ > 0.36f) crow.tint = {2.2f, 1.9f, 1.8f, 1};
        sprites_.push_back(crow);

        for (const Particle& p : particles_) {
            Sprite s;
            s.rect = art_.pixel;
            s.scale = float(p.size);
            s.x = p.x, s.y = p.y - p.z, s.sortY = p.y;
            s.tint = p.tint;
            sprites_.push_back(s);
        }

        Sprite body;
        body.rect = moving_ ? art_.walk[int(walk_) % 4] : art_.idle;
        body.x = player_.x, body.y = body.sortY = player_.y;
        body.flip = facing_ < 0;
        sprites_.push_back(body);
        if (swing_ > 0) {
            float t = 1 - swing_ / kSwing;
            Sprite blade;
            blade.rect = art_.blade;
            blade.spin = true;
            blade.lift = 13;
            blade.angle = -1.5f + 2.3f * smoothstep(0, 0.7f, t);
            if (facing_ < 0) blade.angle = 3.14159f - blade.angle;
            blade.x = player_.x + facing_ * 4 + std::cos(blade.angle) * 9;
            blade.lift -= std::sin(blade.angle) * 9;
            blade.y = player_.y, blade.sortY = player_.y + 0.1f;
            sprites_.push_back(blade);
        }
    }

    // Slow bright specks in the air, wrapped around the camera.
    void addPollen() {
        if (!on.motion) return;
        for (int i = 0; i < 26; ++i) {
            float seed = float(i) * 37.7f;
            float x = seed * 13 + time_ * (5 + float(i % 5)) + 6 * std::sin(time_ * 0.8f + seed);
            float y = seed * 7 + 5 * std::sin(time_ * 0.6f + seed * 2);
            Sprite s;
            s.rect = art_.pixel;
            s.x = cam_.x + std::fmod(std::fmod(x - cam_.x, 480.0f) + 480, 480.0f);
            s.y = kRidge + std::fmod(y, 170.0f);
            s.tint = {0.93f, 0.90f, 0.62f, 1};
            push(s, cam_);
        }
    }

    void quad(const Vec2 (&p)[4], const Rect& r, bool flip, Tint t, float sway, float phase, float fogTop, float fogBottom) {
        float u0 = float(r.x), u1 = float(r.x + r.w), v0 = float(r.y), v1 = float(r.y + r.h);
        if (flip) std::swap(u0, u1);
        const Vertex v[4] = {{p[0], {u0, v0}, t, sway, phase, fogTop}, {p[1], {u1, v0}, t, sway, phase, fogTop},
                             {p[2], {u1, v1}, t, 0, phase, fogBottom}, {p[3], {u0, v1}, t, 0, phase, fogBottom}};
        for (int i : {0, 1, 2, 0, 2, 3}) verts_.push_back(v[i]);
    }

    void push(const Sprite& s, Vec2 cam) {
        float w = float(s.rect.w) * s.scale, h = float(s.rect.h) * s.scale;
        Vec2 p[4];
        if (s.spin) {
            float cx = snap(s.x) - cam.x, cy = snap(s.y - s.lift) - cam.y;
            float c = std::cos(s.angle), n = std::sin(s.angle);
            const float corner[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
            for (int i = 0; i < 4; ++i) {
                float x = corner[i][0] * w / 2, y = corner[i][1] * h / 2;
                p[i] = {cx + x * c - y * n, cy + x * n + y * c};
            }
        } else {
            float left = snap(s.x - w / 2) - cam.x, bottom = snap(s.y) - cam.y;
            if (left > kViewW + 8 || left + w < -8 || bottom - h > kViewH || bottom < 0) return;
            p[0] = {left, bottom - h}, p[1] = {left + w, bottom - h}, p[2] = {left + w, bottom}, p[3] = {left, bottom};
        }
        quad(p, s.rect, s.flip, s.tint, on.motion ? s.sway : 0, s.x * 0.035f, s.fog, s.fog);
    }

    // A full-width layer cut into strips, so fog can change with depth.
    template <class Fog>
    void layerStrips(Vec2 cam, int height, Fog fog) {
        for (int y = 0; y < height; y += 10) {
            int h = std::min(10, height - y);
            float top = float(y) - cam.y, bottom = top + float(h), left = -cam.x, right = left + kWorldW;
            const Vec2 p[4] = {{left, top}, {right, top}, {right, bottom}, {left, bottom}};
            quad(p, {0, y, kWorldW, h}, false, {}, 0, 0, fog(float(y)), fog(float(y + h)));
        }
    }

    const Art& art_;
    Rng rng_;
    std::vector<Sprite> props_, shadows_, foreground_, sprites_;
    std::vector<Particle> particles_;
    std::vector<Vertex> verts_;
    Vec2 player_ = kStart, camera_, cam_;
    float facing_ = 1, walk_ = 0, swing_ = 0, shake_ = 0, time_ = 0, windTime_ = 0;
    bool moving_ = false;
};

void showTitle(Window& window, const Toggles& t, int fps) {
    auto mark = [](bool b) { return b ? "on" : "OFF"; };
    char text[256];
    std::snprintf(text, sizeof text,
                  "Painterly demo | %d fps | 1 low-res %s | 2 parallax %s | 3 y-sort %s | 4 light+fog %s | 5 motion %s | 6 grading %s",
                  fps, mark(t.lowRes), mark(t.parallax), mark(t.ySort), mark(t.light), mark(t.motion), mark(t.grade));
    window.setTitle(text);
}

// painterly_demo --shot out.bmp [--time 3] [--at x y] [--off 46] [--hold D] [--hit]
struct Options {
    const char* shot = nullptr;
    float time = 3;
    bool hit = false, teleport = false;
    Vec2 at;
    std::string off, hold;
};

Options parse(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto next = [&] { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--shot") o.shot = next();
        else if (a == "--time") o.time = float(std::atof(next()));
        else if (a == "--off") o.off = next();
        else if (a == "--hold") o.hold = next();
        else if (a == "--hit") o.hit = true;
        else if (a == "--at") {
            o.at.x = float(std::atof(next()));
            o.at.y = float(std::atof(next()));
            o.teleport = true;
        }
    }
    return o;
}
} // namespace

int main(int argc, char** argv) {
    Options opt = parse(argc, argv);
    Window window;
    Renderer renderer;
    if (!window.open("Painterly demo", kViewW * 3, kViewH * 3, !opt.shot) || !renderer.init()) return 1;

    const Art art = paintArt();
    Demo demo(art);
    bool* toggles[] = {&demo.on.lowRes, &demo.on.parallax, &demo.on.ySort, &demo.on.light, &demo.on.motion, &demo.on.grade};
    for (char c : opt.off)
        if (c >= '1' && c <= '6') *toggles[c - '1'] = false;
    if (opt.teleport) demo.teleport(opt.at);

    if (opt.shot) {
        Input in;
        for (char c : opt.hold) in.down[static_cast<unsigned char>(c)] = true;
        int frames = int(opt.time * 60);
        for (int i = 0; i < frames; ++i) {
            in.pressed[VK_SPACE] = opt.hit && i == frames - 14;
            demo.update(in, 1 / 60.0f);
        }
        demo.render(renderer, 3);
        GLenum error = glGetError();
        if (error) std::fprintf(stderr, "OpenGL error 0x%x\n", error);
        return renderer.screenshot(opt.shot, 3) && !error ? 0 : 1;
    }

    showTitle(window, demo.on, 0);
    int frames = 0, fps = 0;
    double fpsStart = Window::seconds();
    Input in;
    double last = Window::seconds();
    while (window.pump(in) && !in.pressed[VK_ESCAPE]) {
        bool changed = false;
        for (int i = 0; i < 6; ++i)
            if (in.pressed['1' + i]) *toggles[i] = !*toggles[i], changed = true;
        if (in.pressed['0']) demo.on = Toggles{}, changed = true;
        ++frames;
        if (Window::seconds() - fpsStart >= 1) {
            fps = int(frames / (Window::seconds() - fpsStart) + 0.5);
            frames = 0, fpsStart = Window::seconds(), changed = true;
        }
        if (changed) showTitle(window, demo.on, fps);
        if (in.pressed['R']) std::printf(renderer.loadShaders() ? "shaders reloaded\n" : "shader error, kept the old one\n");
        if (in.pressed[VK_F11]) window.toggleFullscreen();

        double now = Window::seconds();
        float dt = std::min(float(now - last), 0.05f);
        last = now;
        demo.update(in, dt);
        if (window.width() > 0 && window.height() > 0) {
            int scale = std::max(1, std::min(window.width() / kViewW, window.height() / kViewH));
            demo.render(renderer, scale);
            renderer.present(window.width(), window.height());
        }
        window.swap();
    }
    return 0;
}
