#include "grass.h"
#include <engine/files.h>
#include <glm/gtc/noise.hpp>

static const int pictureSize = 64; // units

static const Image& groundImage() {
    static const Image image{assetPath("ground.png")};
    return image;
}

static int mirrored(int pixel, int size) {
    const int place = ((pixel % (2 * size)) + 2 * size) % (2 * size); // also for numbers below 0
    return place < size ? place : 2 * size - 1 - place;
}

glm::vec3 groundColor(glm::vec3 position) {
    const Image& image = groundImage();
    const glm::vec2 size(image.width, image.height);
    const glm::ivec2 pixel(glm::floor((glm::vec2(position.x, position.z) / float(pictureSize) + 0.5f) * size));
    return image.color(mirrored(pixel.x, image.width), mirrored(pixel.y, image.height));
}

Image groundPiece(glm::ivec2 place, int size) {
    const Image& image = groundImage();
    const glm::ivec2 perUnit = glm::ivec2(image.width, image.height) / pictureSize, corner = (place + pictureSize / 2) * perUnit;
    Image piece(size * perUnit.x, size * perUnit.y);
    for (int y = 0; y < piece.height; ++y)
        for (int x = 0; x < piece.width; ++x)
            piece.pixels[size_t(y) * piece.width + x] = image.pixels[size_t(mirrored(corner.y + y, image.height)) * image.width + mirrored(corner.x + x, image.width)];
    return piece;
}

bool isGreen(glm::vec3 color) { return color.g > color.r && color.g > color.b; }

float highGrass(glm::vec3 position) {
    const float border = 0.2f, middle = 0.45f; // a lower border makes more and larger patches
    float noise = glm::perlin(glm::vec2(position.x, position.z) * 0.2f); // from about -0.7 to 0.7
    if (noise < border) return 0;
    return glm::mix(0.4f, 1.0f, glm::min((noise - border) / (middle - border), 1.0f));
}

float grassAt(glm::vec3 position) {
    if (position.y > 0.05f) return 0; // he stands on a floor
    float height = highGrass(position);
    if (height == 0) return 0;
    int green = 0; // of 9 points around his feet, so a single flower doesn't count as a path
    for (int x = -1; x <= 1; ++x)
        for (int z = -1; z <= 1; ++z) green += isGreen(groundColor(position + glm::vec3(x, 0, z) * 0.2f));
    return height * float(green) / 9;
}
