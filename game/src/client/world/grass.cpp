#include "grass.h"
#include "shared/grass.h"
#include <engine/renderer/camera.h>
#include <random>

// An upright rectangle, from its bottom left corner. The wind moves the top and the bottom by a
// different amount. The normal points up,
// so the blade gets the same light as the ground.
static void addUpright(std::vector<Vertex>& vertices, glm::vec3 corner, float width, float height, glm::vec3 color,
                       float bottomSway, float topSway, glm::vec2 root) {
    glm::vec3 right(width, 0, 0), up(0, height, 0);
    for (glm::vec3 place : {corner, corner + right, corner + right + up, corner, corner + right + up, corner + up})
        vertices.push_back({place, {0, 1, 0}, color, place.y > corner.y ? topSway : bottomSway, root});
}

// How high the grass is at every pixel of the ground, but only worked out once for each square of 4 by 4 of them, to start faster.
class HighGrassMap {
public:
    HighGrassMap(const GroundPiece& piece, glm::vec2 corner, float size) : piece(piece), columns(piece.image.width / cell + 1) {
        const Image& ground = piece.image;
        for (int y = 0; y < ground.height; y += cell)
            for (int x = 0; x < columns * cell; x += cell)
                heights.push_back(highGrass({corner.x + float(x) / ground.width * size, 0, corner.y + float(y) / ground.height * size}));
    }
    float at(int x, int y) const {
        const float height = heights[y / cell * columns + x / cell];
        return height > 0 && typeOf(piece.kinds[size_t(y) * piece.image.width + x]).high ? height : 0;
    }

private:
    static const int cell = 4;
    const GroundPiece& piece;
    int columns;
    std::vector<float> heights;
};

void darkenBelowGrass(GroundPiece& piece, glm::vec2 corner, float size) {
    Image& ground = piece.image;
    const HighGrassMap high(piece, corner, size);
    for (int y = 0; y < ground.height; ++y)
        for (int x = 0; x < ground.width; ++x) {
            if (high.at(x, y) == 0 || !isGreen(ground.color(x, y))) continue;
            glm::u8vec4& pixel = ground.pixels[y * ground.width + x];
            pixel = glm::u8vec4(glm::vec3(pixel) * glm::vec3(0.55f, 0.65f, 0.60f), pixel.a);
        }
}

std::vector<Vertex> makeGrass(const GroundPiece& piece, glm::vec2 corner, float size, const std::vector<glm::vec4>& covered) {
    const Image& ground = piece.image;
    // Which pixels of the ground are covered, so we don't have to go through the list for every blade.
    std::vector<bool> hidden(size_t(ground.width) * ground.height);
    const glm::vec2 pixels = glm::vec2(ground.width, ground.height) / size;
    for (glm::vec4 place : covered) {
        const glm::ivec2 low = glm::max(glm::ivec2((glm::vec2(place.x, place.y) - corner) * pixels), 0);
        const glm::ivec2 high = glm::min(glm::ivec2((glm::vec2(place.z, place.w) - corner) * pixels), glm::ivec2(ground.width, ground.height));
        for (int y = low.y; y < high.y; ++y)
            for (int x = low.x; x < high.x; ++x) hidden[size_t(y) * ground.width + x] = true;
    }

    std::mt19937 random(unsigned(int(corner.x) * 7919 + int(corner.y))); // each place always has the same grass
    std::uniform_int_distribution<int> oneIn(0, 8), oneInHigh(0, 3), extra(0, 3), lean(-1, 1);
    std::uniform_real_distribution<float> tone(0.92f, 1.08f);

    // One pixel of the ground image is one pixel on the screen. Blades start exactly on a pixel
    // and are one wide, so they never fall between two pixels and flicker. The shader turns them to the camera.
    float pixelX = size / ground.width;
    float pixelZ = size / ground.height;
    float pixelY = pixelX / glm::cos(Camera().pitch); // the camera's tilt makes upright things look shorter

    const glm::vec3 highColor(0.20f, 0.37f, 0.17f), highTip(0.40f, 0.56f, 0.24f), seeds(0.80f, 0.74f, 0.40f);
    const HighGrassMap high(piece, corner, size);
    std::vector<Vertex> vertices;
    for (int y = 0; y < ground.height; ++y)
        for (int x = 0; x < ground.width; ++x) {
            const float deep = high.at(x, y);
            if ((deep > 0 ? oneInHigh(random) : oneIn(random)) != 0) continue;
            glm::vec3 color = ground.color(x, y);
            if (!typeOf(piece.kinds[size_t(y) * ground.width + x]).grass || !isGreen(color)) continue;

            glm::vec3 root(x * pixelX, 0, (y + 1) * pixelZ);
            int height = 2 + extra(random) + int(deep * 11); // in pixels
            int tip = height / 2;
            float sway = glm::min(height * 0.35f, 3.0f); // tall blades bend further
            glm::vec2 windPoint(root.x, root.z);
            // High grass has its own colors and pale seeds at the top, so it also stands out from above and from far away.
            glm::vec3 tipColor = color * 1.12f;
            if (deep > 0) {
                color = glm::mix(color, highColor, 0.8f);
                tipColor = extra(random) == 0 ? seeds : highTip;
                if (tipColor == seeds) tip = 3;
            }
            const float shade = tone(random);
            color *= shade;
            tipColor *= shade;

            // The lower part, then a lighter tip that may lean one pixel to a side.
            const float leaning = float(lean(random)); // also for hidden ones, so the rest stays the same
            if (hidden[size_t(y) * ground.width + x]) continue;
            addUpright(vertices, root, pixelX, (height - tip) * pixelY, color, 0, sway * 0.4f, windPoint);
            root += glm::vec3(leaning * pixelX, (height - tip) * pixelY, 0);
            addUpright(vertices, root, pixelX, tip * pixelY, tipColor, sway * 0.4f, sway, windPoint);
        }
    return vertices;
}
