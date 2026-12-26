#include "art.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {
// A small fixed palette does most of the work of holding the picture together.
const Ramp kGrass = {hex(0x5C6B45), hex(0x707C48), hex(0x858C50), hex(0x989A5A), hex(0xACA86A)};
const Ramp kFar = {hex(0x4A739B), hex(0x527DA5), hex(0x5B88AF), hex(0x6793B8)};
const Ramp kPath = {hex(0x6A4C40), hex(0x7E5C4A), hex(0x906C56), hex(0xA58169)};
const Ramp kBush = {hex(0x2B4636), hex(0x38583A), hex(0x4A6B40), hex(0x62804A)};
const Ramp kRidgeBush = {hex(0x35586A), hex(0x3F6872), hex(0x4C7A7C), hex(0x5D8C88)};
const Ramp kFarBush = {hex(0x3F668C), hex(0x476F95), hex(0x4F799E)};
const Ramp kTree = {hex(0x173346), hex(0x1D3F50), hex(0x26505C), hex(0x33636A)};
const Ramp kNear = {hex(0x0B151D), hex(0x0F1D26), hex(0x142630), hex(0x1A303A)};

float pathCenter(float x) {
    return 318 - 100 * smoothstep(250, 700, x) + 7 * std::sin(x * 0.021f);
}

float ridgeAt(float x) { return kRidge + 10 * (fbm(x * 0.02f, 7.3f, 40) - 0.5f); }

Canvas paintFarField() {
    Canvas c(kWorldW, 270);
    Rng rng(11);
    auto shade = [](float x, float y) {
        return std::clamp(fbm(x * 0.012f, y * 0.035f, 3) * 1.5f - 0.25f, 0.0f, 0.999f);
    };
    for (int y = 0; y < c.h; ++y)
        for (int x = 0; x < c.w; ++x) c.set(x, y, pick(kFar, shade(float(x), float(y))));

    // Broad horizontal strokes break up the flat areas.
    for (int i = 0; i < 9000; ++i) {
        float x = rng.range(0, float(c.w)), y = rng.range(0, float(c.h)), len = rng.range(3, 14);
        Color col = pick(kFar, std::clamp(shade(x, y) + rng.range(-0.25f, 0.25f), 0.0f, 0.999f));
        c.line({x, y}, {x + len, y + len * rng.range(0.05f, 0.35f)}, col, rng.range(1, 2.4f));
    }
    // Pale glints, in groups.
    for (int i = 0; i < 130; ++i) {
        float gx = rng.range(0, float(c.w)), gy = rng.range(0, float(c.h));
        Color col = rng.unit() < 0.4f ? hex(0x9CCBDC) : hex(0x80B2CC);
        for (int k = rng.integer(2, 7); k > 0; --k) {
            float x = gx + rng.range(-16, 16), y = gy + rng.range(-5, 5), len = rng.range(3, 11);
            c.line({x, y}, {x + len, y + len * 0.3f}, col, rng.range(1, 2.5f));
        }
    }
    for (int i = 0; i < 46; ++i) {
        float x = rng.range(0, float(c.w)), y = rng.range(20, float(c.h)), s = rng.range(9, 24);
        foliage(c, x, y, s * 1.5f, s * 0.6f, kFarBush, rng, 1.5f);
    }
    for (int i = 0; i < 60; ++i) {
        float gx = rng.range(0, float(c.w)), gy = rng.range(60, float(c.h));
        for (int k = 0; k < 7; ++k)
            c.set(int(gx + rng.range(-12, 12)), int(gy + rng.range(-6, 6)), hex(0x8585D0));
    }
    return c;
}

Canvas paintGround() {
    Canvas c(kWorldW, kWorldH);
    Rng rng(23);
    for (int x = 0; x < c.w; ++x)
        for (int y = int(ridgeAt(float(x))); y < c.h; ++y) {
            float fx = float(x), fy = float(y), d = pathDistance(fx, fy);
            Color col = pick(kGrass, grassShade(fx, fy));
            if (d < 1) {
                // Streaks that run along the path, lighter in the middle.
                float along = noise(fx * 0.05f, (fy - pathCenter(fx)) * 0.45f, 9);
                float fine = noise(fx * 0.25f, (fy - pathCenter(fx)) * 0.9f, 10);
                col = pick(kPath, std::clamp(0.35f * along + 0.35f * fine + 0.45f * (1 - d), 0.0f, 0.999f));
            }
            c.set(x, y, col);
        }

    // Puddles, then pebbles and ruts.
    for (Vec2 p : {Vec2{548, 0}, Vec2{505, 5}, Vec2{668, -3}, Vec2{310, 3}, Vec2{840, 2}, Vec2{120, -2}}) {
        float y = pathCenter(p.x) + p.y, slope = std::atan((pathCenter(p.x + 8) - pathCenter(p.x - 8)) / 16) * 0.6f;
        float r = p.x == 505 ? 7.0f : 14.0f;
        c.ellipse(p.x, y, r + 2, r * 0.25f + 1.5f, kPath[0], slope);
        c.ellipse(p.x, y, r, r * 0.25f, hex(0x4C80B0), slope);
        c.ellipse(p.x + 1, y - 0.5f, r * 0.6f, r * 0.12f, hex(0x86B6D2), slope);
    }
    for (int i = 0; i < 1500; ++i) {
        float x = rng.range(0, float(c.w)), y = pathCenter(x) + rng.range(-14, 14);
        if (pathDistance(x, y) > 0.95f) continue;
        float len = rng.range(1, 4);
        c.line({x, y}, {x + len, y - len * 0.2f}, rng.unit() < 0.6f ? hex(0x523A34) : kPath[3]);
    }

    // Grass strokes, back to front. Skipping the path but not its rim gives it a ragged edge.
    for (int y = int(kRidge) - 8; y < c.h + 6; ++y)
        for (int i = 0; i < c.w / 5; ++i) {
            float x = rng.range(0, float(c.w)), fy = float(y);
            if (fy < ridgeAt(x) - 1 || pathDistance(x, fy) < rng.range(0.75f, 1.1f)) continue;
            float depth = std::clamp((fy - kRidge) / 180, 0.0f, 1.0f);
            float len = rng.range(2, 4 + 3 * depth);
            float shade = std::clamp(grassShade(x, fy) + rng.range(-0.17f, 0.17f), 0.0f, 0.999f);
            c.line({x, fy}, {x + rng.range(-1.5f, 1.5f), fy - len}, pick(kGrass, shade));
        }
    return c;
}

Canvas paintWheel() {
    // Painted at 3x so its edges stay clean while it turns.
    const float r = 74, m = 75;
    Canvas c(150, 150);
    const Color colors[] = {hex(0xB9532E), hex(0xD8D6C4), hex(0xCB6A3C), hex(0xE0A872), hex(0xC25A32), hex(0xC4CDBF)};
    auto at = [&](float a, float d) { return Vec2{m + std::cos(a) * d * r, m + std::sin(a) * d * r}; };
    for (int i = 0; i < 12; ++i) {
        float a = float(i) * 6.28318f / 12, outer = i == 7 ? 0.8f : 1.0f; // one broken blade
        Color col = colors[i % 6];
        Color dark = {std::uint8_t(col.r * 0.78f), std::uint8_t(col.g * 0.74f), std::uint8_t(col.b * 0.8f), 255};
        c.polygon({at(a - 0.13f, 0.24f), at(a + 0.13f, 0.24f), at(a + 0.20f, outer), at(a - 0.20f, outer)}, col);
        c.polygon({at(a + 0.05f, 0.24f), at(a + 0.13f, 0.24f), at(a + 0.20f, outer), at(a + 0.09f, outer)}, dark);
    }
    for (float ring : {0.60f, 0.90f})
        for (int i = 0; i < 96; ++i)
            c.line(at(float(i) * 0.06545f, ring), at(float(i + 1) * 0.06545f, ring), hex(0x2A2630), 4);
    for (int i = 0; i < 6; ++i)
        c.line(at(float(i) * 1.0472f + 0.26f, 0), at(float(i) * 1.0472f + 0.26f, 0.9f), hex(0x3A3238), 3);
    c.ellipse(m, m, 14, 14, hex(0x8E3F26));
    c.ellipse(m - 2, m - 2, 9, 9, hex(0xD2683A));
    return c;
}

Canvas paintTower() {
    Canvas c(64, 98);
    const Color dark = hex(0x3A3440), mid = hex(0x574650), light = hex(0x7A5E5E);
    struct Leg { Vec2 top, base; };
    const Leg back{{32, 6}, {31, 74}}, left{{26, 6}, {7, 83}}, right{{39, 6}, {57, 88}}, front{{33, 6}, {35, 96}};
    auto at = [](const Leg& l, float t) {
        return Vec2{l.top.x + (l.base.x - l.top.x) * t, l.top.y + (l.base.y - l.top.y) * t};
    };
    auto braces = [&](const Leg& a, const Leg& b, Color col) {
        const float levels[] = {0.10f, 0.36f, 0.64f, 0.92f};
        for (int i = 0; i < 3; ++i) {
            c.line(at(a, levels[i]), at(b, levels[i + 1]), col);
            c.line(at(b, levels[i]), at(a, levels[i + 1]), col);
            c.line(at(a, levels[i]), at(b, levels[i]), col);
        }
    };
    braces(left, back, dark);
    braces(back, right, dark);
    c.line(back.top, back.base, dark, 2);
    braces(left, front, mid);
    braces(front, right, mid);
    for (const Leg& l : {left, right, front}) {
        c.line(l.top, l.base, dark, 4);
        c.line({l.top.x - 1, l.top.y}, {l.base.x - 1, l.base.y}, l.base.x < 40 ? light : mid, 2);
    }
    c.polygon({{34, 2}, {60, 10}, {62, 17}, {50, 14}, {34, 7}}, hex(0xB98152)); // tail vane
    c.line({34, 6}, {60, 16}, hex(0x7C5238));
    return c;
}

Canvas paintTree() {
    Canvas c(150, 170);
    Rng rng(77);
    c.line({30, 168}, {62, 62}, hex(0x1B2A38), 7);
    c.line({36, 146}, {96, 72}, hex(0x1B2A38), 5);
    c.line({33, 160}, {58, 72}, hex(0x2A3C48), 2);
    foliage(c, 70, 62, 56, 48, kTree, rng, 3.2f);
    foliage(c, 100, 78, 38, 26, kTree, rng, 3.0f);
    return c;
}

Canvas paintScarecrow() {
    Canvas c(26, 34);
    c.line({12, 8}, {12, 33}, hex(0x4A3530), 2);
    c.line({2, 14}, {23, 14}, hex(0x5E443A), 2);
    c.polygon({{6, 12}, {19, 12}, {18, 25}, {15, 23}, {12, 26}, {9, 23}, {7, 25}}, hex(0x8E3B35));
    c.polygon({{13, 12}, {19, 12}, {18, 25}, {15, 23}, {13, 25}}, hex(0x6C2C33));
    c.line({9, 16}, {9, 21}, hex(0xB45A48));
    for (int i = 0; i < 4; ++i) {
        c.set(1 + i % 2, 13 + i, hex(0xD9B45E));
        c.set(23 + i % 2, 13 + i, hex(0xD9B45E));
    }
    c.ellipse(12.5f, 8, 4, 4, hex(0xC9A56B));
    c.set(12, 8, hex(0x2A2226));
    c.set(15, 8, hex(0x2A2226));
    c.line({5, 5}, {20, 5}, hex(0x54402F), 1);
    c.polygon({{9, 5}, {10, 0}, {15, 0}, {17, 5}}, hex(0x6B5239));
    return c;
}

Color playerColor(char k) {
    switch (k) {
    case 'h': return hex(0x55272A);
    case 'H': return hex(0x7E3F30);
    case 's': return hex(0xDDA27C);
    case 'S': return hex(0xB57A5C);
    case 'b': return hex(0x2F6AA0);
    case 'B': return hex(0x4C93C6);
    case 'd': return hex(0x244A74);
    case 'p': return hex(0xC9782E);
    case 'P': return hex(0xE8A24C);
    case 'q': return hex(0x8C4C24);
    case 'k': return hex(0x241F2E);
    case 't': return hex(0x2D2F47);
    case 'T': return hex(0x434766);
    case 'o': return hex(0xC8652E);
    case 'O': return hex(0x8A4222);
    default: return {};
    }
}

const char* const kBody[18] = {
    "......hhhhh.....", ".....hHHHHhh....", "....hHHHHHHh....", "....hhHHHsss....", "....hhhHssks....",
    "....hhhSssss....", ".....hhSsss.....", "......hSSs......", "...ppqdbbbb.....", "..pPPpqbBBbb....",
    ".pPPPpqbBBBbb...", ".pPPPpqdbBBbb...", ".pPPppqdbbBSb...", ".pPpppqdbbbsS...", ".qppppqddbbb....",
    "..qqqqqddbbb....", "......kkkkkk....", "......tTTttt....",
};
const char* const kLegs[3][8] = {
    {"......tTtttt....", "......tTttTt....", "......tTt.Tt....", "......tT..Tt....", "......tt..tt....",
     "......tt..tt....", "......oo..oo....", "......ooo.ooo..."},
    {"......tTtttt....", ".....tTttTTt....", ".....tTt..tTt...", "....tTt....tT...", "....tt.....tt...",
     "...Ott......tt..", "...OO.......oo..", "...OOo......ooo."},
    {"......tTtttt....", "......tTtttt....", "......tTttt.....", "......tTtt......", ".......ttOO.....",
     ".......tt.O.....", ".......oo.......", ".......ooo......"},
};

Canvas paintPlayer(int legs, int bob) {
    Canvas c(16, 27);
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 16; ++x) c.set(x, y + 19, playerColor(kLegs[legs][y][x]));
    for (int y = 0; y < 18; ++y)
        for (int x = 0; x < 16; ++x)
            if (kBody[y][x] != '.') c.set(x, y + 1 + bob, playerColor(kBody[y][x]));
    return c;
}

Canvas paintBush(int w, int h, const Ramp& ramp, Rng& rng, float dab) {
    Canvas c(w, h);
    foliage(c, float(w) / 2, float(h) * 0.55f, float(w) * 0.44f, float(h) * 0.44f, ramp, rng, dab);
    return c;
}

Canvas paintTuft(const Ramp& ramp, int shade, Rng& rng) {
    Canvas c(9, 10);
    for (int i = 0; i < 6; ++i) {
        float x = rng.range(2.5f, 6.5f), len = rng.range(4, 9);
        float s = (float(shade) + 0.5f) / 5 + rng.range(-0.2f, 0.2f);
        c.line({x, 9.5f}, {x + (x - 4.5f) * 0.8f, 9.5f - len}, pick(ramp, std::clamp(s, 0.0f, 0.999f)));
    }
    return c;
}

Canvas paintFlower(Color petal, Rng& rng) {
    Canvas c(9, 13);
    for (int i = 0; i < 3; ++i) {
        float x = rng.range(2, 7), len = rng.range(5, 11);
        Vec2 top{x + rng.range(-1, 1), 12.5f - len};
        c.line({x, 12.5f}, top, kGrass[0]);
        c.set(int(top.x), int(top.y), petal);
        c.set(int(top.x) + 1, int(top.y), petal);
        c.set(int(top.x), int(top.y) + 2, petal);
    }
    return c;
}

// Packs sprites into one texture, so a whole scene is a single draw call.
class Atlas {
public:
    Atlas() : canvas_(1024, 1024) {}
    Rect add(const Canvas& s) {
        if (x_ + s.w > canvas_.w) x_ = 0, y_ += row_ + 1, row_ = 0;
        if (y_ + s.h > canvas_.h) std::fprintf(stderr, "atlas is full\n");
        Rect r{x_, y_, s.w, s.h};
        for (int y = 0; y < s.h; ++y)
            for (int x = 0; x < s.w; ++x) canvas_.set(r.x + x, r.y + y, s.get(x, y));
        x_ += s.w + 1;
        row_ = std::max(row_, s.h);
        return r;
    }
    const Canvas& canvas() const { return canvas_; }

private:
    Canvas canvas_;
    int x_ = 0, y_ = 0, row_ = 0;
};
} // namespace

float grassShade(float x, float y) {
    return std::clamp(fbm(x * 0.018f, y * 0.045f, 5) * 1.5f - 0.2f, 0.0f, 0.999f);
}

float pathDistance(float x, float y) {
    float halfWidth = 11 + 5 * noise(x * 0.04f, 2.5f, 8);
    return std::abs(y - pathCenter(x)) / halfWidth;
}

Art paintArt() {
    Art art;
    art.farField = uploadTexture(paintFarField());
    art.ground = uploadTexture(paintGround());

    Atlas atlas;
    Rng rng(5);
    art.foreground.push_back(atlas.add(paintBush(210, 170, kNear, rng, 4.5f)));
    art.foreground.push_back(atlas.add(paintBush(190, 80, kNear, rng, 4.0f)));
    art.foreground.push_back(atlas.add(paintBush(150, 110, kNear, rng, 4.5f)));
    art.tree = atlas.add(paintTree());
    art.wheel = atlas.add(paintWheel());
    art.tower = atlas.add(paintTower());
    for (int i = 0; i < 5; ++i)
        art.bushes.push_back(atlas.add(paintBush(rng.integer(48, 72), rng.integer(32, 42), kBush, rng, 2.2f)));
    for (int i = 0; i < 4; ++i)
        art.ridgeBushes.push_back(atlas.add(paintBush(rng.integer(36, 64), rng.integer(18, 30), kRidgeBush, rng, 2.0f)));
    art.scarecrow = atlas.add(paintScarecrow());
    art.idle = atlas.add(paintPlayer(0, 0));
    art.walk[0] = atlas.add(paintPlayer(1, 0));
    art.walk[1] = atlas.add(paintPlayer(2, -1));
    art.walk[2] = art.walk[0];
    art.walk[3] = art.walk[1];

    Canvas blade(16, 3);
    blade.line({0, 1}, {4, 1}, hex(0x6B4430), 2);
    blade.line({5, 1}, {14, 1}, hex(0xD6DDDA));
    blade.line({5, 2}, {12, 2}, hex(0x8C9CA6));
    art.blade = atlas.add(blade);

    Canvas blob(48, 16);
    blob.ellipse(24, 8, 23, 7, hex(0xFFFFFF));
    art.blob = atlas.add(blob);

    Canvas pixel(1, 1);
    pixel.set(0, 0, hex(0xFFFFFF));
    art.pixel = atlas.add(pixel);

    Canvas rock(18, 11);
    rock.polygon({{1, 10}, {3, 4}, {8, 1}, {14, 3}, {17, 10}}, hex(0x5A6068));
    rock.polygon({{3, 8}, {4, 4}, {8, 1}, {13, 3}, {9, 6}}, hex(0x8A9088));
    art.rock = atlas.add(rock);

    Canvas post(44, 26);
    for (float x : {4.0f, 36.0f}) {
        post.line({x, 3}, {x + 1, 25}, hex(0x2C2830), 4);
        post.line({x - 1, 4}, {x, 25}, hex(0x4A3E42), 1);
    }
    post.line({0, 9}, {43, 12}, hex(0x3A3238), 2);
    post.line({0, 17}, {43, 18}, hex(0x342D35), 2);
    art.post = atlas.add(post);

    for (int shade = 0; shade < 5; ++shade)
        for (int i = 0; i < 5; ++i) art.grass[shade].push_back(atlas.add(paintTuft(kGrass, shade, rng)));
    for (Color petal : {hex(0x8A7FD6), hex(0x7468C8), hex(0xE3E0CF), hex(0xD98B45), hex(0x9C8BE0)})
        art.flowers.push_back(atlas.add(paintFlower(petal, rng)));

    art.atlas = uploadTexture(atlas.canvas());
    return art;
}
