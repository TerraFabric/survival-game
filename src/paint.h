// A tiny CPU paint program. It exists only to make placeholder art without
// image files; real art would be painted by hand and loaded from PNGs.
#pragma once
#include <cstdint>
#include <initializer_list>
#include <vector>

struct Vec2 { float x = 0, y = 0; };
struct Color { std::uint8_t r = 0, g = 0, b = 0, a = 0; };
using Ramp = std::vector<Color>; // dark to light

constexpr Color hex(std::uint32_t rgb) {
    return {std::uint8_t(rgb >> 16), std::uint8_t(rgb >> 8), std::uint8_t(rgb), 255};
}

class Rng {
public:
    explicit Rng(std::uint32_t seed) : state_(seed * 2654435761u | 1u) {}
    float unit(); // [0, 1)
    float range(float lo, float hi) { return lo + (hi - lo) * unit(); }
    int integer(int lo, int hi) { return lo + int(unit() * float(hi - lo + 1)); } // inclusive

private:
    std::uint32_t state_;
};

float smoothstep(float lo, float hi, float x);
float noise(float x, float y, std::uint32_t seed = 0); // smooth value noise, [0, 1]
float fbm(float x, float y, std::uint32_t seed = 0);   // three octaves of it
Color pick(const Ramp& ramp, float t);                  // t in [0, 1], hard steps

struct Canvas {
    int w, h;
    std::vector<Color> px;

    Canvas(int width, int height) : w(width), h(height), px(std::size_t(width) * height) {}
    bool inside(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
    Color get(int x, int y) const { return inside(x, y) ? px[std::size_t(y) * w + x] : Color{}; }
    void set(int x, int y, Color c) { if (inside(x, y)) px[std::size_t(y) * w + x] = c; }

    void line(Vec2 a, Vec2 b, Color c, float thickness = 1);
    void ellipse(float cx, float cy, float rx, float ry, Color c, float angle = 0);
    void polygon(const std::vector<Vec2>& points, Color c);
};

// A clump of leaves: overlapping brush dabs, dark ones first, lighter ones
// towards the top left where the light comes from.
void foliage(Canvas& canvas, float cx, float cy, float rx, float ry, const Ramp& ramp, Rng& rng,
             float dab = 2.0f);
