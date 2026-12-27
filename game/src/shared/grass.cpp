#include "grass.h"
#include "components.h"
#include <engine/files.h>
#include <glm/gtc/noise.hpp>

const Image& groundImage() {
    static const Image image{assetPath("ground.png")};
    return image;
}

glm::vec3 groundColor(glm::vec3 position) {
    const Image& image = groundImage();
    glm::vec2 place = glm::vec2(position.x, position.z) / mapSize + 0.5f; // 0 to 1
    glm::ivec2 size(image.width, image.height);
    glm::ivec2 pixel = glm::clamp(glm::ivec2(glm::floor(place * glm::vec2(size))), glm::ivec2(0), size - 1);
    return image.color(pixel.x, pixel.y);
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
