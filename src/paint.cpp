#include "paint.h"
#include <algorithm>
#include <cmath>

float Rng::unit() {
    state_ ^= state_ << 13;
    state_ ^= state_ >> 17;
    state_ ^= state_ << 5;
    return float(state_ >> 8) / 16777216.0f;
}

float smoothstep(float lo, float hi, float x) {
    float t = std::clamp((x - lo) / (hi - lo), 0.0f, 1.0f);
    return t * t * (3 - 2 * t);
}

static float hash(int x, int y, std::uint32_t seed) {
    std::uint32_t h = std::uint32_t(x) * 374761393u + std::uint32_t(y) * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return float((h ^ (h >> 16)) & 0xFFFFFF) / 16777215.0f;
}

float noise(float x, float y, std::uint32_t seed) {
    int ix = int(std::floor(x)), iy = int(std::floor(y));
    float fx = smoothstep(0, 1, x - float(ix)), fy = smoothstep(0, 1, y - float(iy));
    float top = std::lerp(hash(ix, iy, seed), hash(ix + 1, iy, seed), fx);
    float bottom = std::lerp(hash(ix, iy + 1, seed), hash(ix + 1, iy + 1, seed), fx);
    return std::lerp(top, bottom, fy);
}

float fbm(float x, float y, std::uint32_t seed) {
    return (noise(x, y, seed) * 4 + noise(x * 2.1f, y * 2.1f, seed + 1) * 2 +
            noise(x * 4.3f, y * 4.3f, seed + 2)) / 7;
}

Color pick(const Ramp& ramp, float t) {
    int last = int(ramp.size()) - 1;
    return ramp[std::size_t(std::clamp(int(t * float(last + 1)), 0, last))];
}

void Canvas::line(Vec2 a, Vec2 b, Color c, float thickness) {
    float dx = b.x - a.x, dy = b.y - a.y;
    int steps = std::max(1, int(std::ceil(std::max(std::abs(dx), std::abs(dy)))));
    int t = std::max(1, int(std::lround(thickness)));
    for (int i = 0; i <= steps; ++i) {
        float f = float(i) / float(steps);
        int x = int(std::floor(a.x + dx * f)) - t / 2, y = int(std::floor(a.y + dy * f)) - t / 2;
        for (int oy = 0; oy < t; ++oy)
            for (int ox = 0; ox < t; ++ox) set(x + ox, y + oy, c);
    }
}

void Canvas::ellipse(float cx, float cy, float rx, float ry, Color c, float angle) {
    float reach = std::max(rx, ry) + 1, ca = std::cos(angle), sa = std::sin(angle);
    for (int y = int(cy - reach); y <= int(cy + reach); ++y)
        for (int x = int(cx - reach); x <= int(cx + reach); ++x) {
            float px_ = float(x) + 0.5f - cx, py = float(y) + 0.5f - cy;
            float u = (px_ * ca + py * sa) / rx, v = (-px_ * sa + py * ca) / ry;
            if (u * u + v * v <= 1) set(x, y, c);
        }
}

void Canvas::polygon(const std::vector<Vec2>& p, Color c) {
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            float fx = float(x) + 0.5f, fy = float(y) + 0.5f;
            bool in = false;
            for (std::size_t i = 0, j = p.size() - 1; i < p.size(); j = i++)
                if ((p[i].y > fy) != (p[j].y > fy) &&
                    fx < (p[j].x - p[i].x) * (fy - p[i].y) / (p[j].y - p[i].y) + p[i].x)
                    in = !in;
            if (in) set(x, y, c);
        }
}

void foliage(Canvas& canvas, float cx, float cy, float rx, float ry, const Ramp& ramp, Rng& rng, float dab) {
    struct Lump { float x, y, r; };
    std::vector<Lump> lumps;
    int lumpCount = std::clamp(int(rx * ry / (dab * dab * 14)), 7, 13); // too many and it turns into an oval
    for (int i = 0; i < lumpCount; ++i) {
        float a = rng.range(0, 6.283f), d = std::sqrt(rng.unit()) * 0.68f;
        lumps.push_back({cx + std::cos(a) * d * rx, cy + std::sin(a) * d * ry, rng.range(0.34f, 0.52f)});
    }
    std::sort(lumps.begin(), lumps.end(), [](const Lump& a, const Lump& b) { return a.y < b.y; });

    // Solid dark mass with a ragged edge.
    for (const Lump& l : lumps) {
        canvas.ellipse(l.x, l.y, l.r * rx * 0.8f, l.r * ry * 0.95f, ramp[0]);
        for (int i = 0; i < 16; ++i) {
            float a = rng.range(0, 6.283f), d = rng.range(0.7f, 1.02f);
            canvas.ellipse(l.x + std::cos(a) * d * l.r * rx, l.y + std::sin(a) * d * l.r * ry,
                           dab * rng.range(0.6f, 1.2f), dab * rng.range(0.4f, 0.7f), ramp[0], a);
        }
    }
    // Each lump is lit on its own, which gives the clumpy hand-painted look.
    int shades = int(ramp.size());
    for (const Lump& l : lumps)
        for (int s = 1; s < shades; ++s) {
            float f = float(s) / float(shades);
            int dabs = int(16 * (1.15f - f));
            for (int i = 0; i < dabs; ++i) {
                float a = rng.range(0, 6.283f), d = std::sqrt(rng.unit()) * (1.0f - 0.6f * f);
                float x = l.x + (std::cos(a) * d - 0.35f * f) * l.r * rx;
                float y = l.y + (std::sin(a) * d - 0.55f * f) * l.r * ry;
                canvas.ellipse(x, y, dab * rng.range(0.5f, 1.1f), dab * rng.range(0.35f, 0.6f),
                               ramp[std::size_t(s)], rng.range(-0.9f, 0.9f));
            }
        }
}
