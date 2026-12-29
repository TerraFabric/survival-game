#include "grass.h"
#include "ground.h"
#include <glm/gtc/noise.hpp>

bool isGreen(glm::vec3 color) { return color.g > color.r && color.g > color.b; }

float highGrass(glm::vec3 position) {
    const float border = 0.2f, middle = 0.45f; // a lower border makes more and larger patches
    float noise = glm::perlin(glm::vec2(position.x, position.z) * 0.2f); // from about -0.7 to 0.7
    if (noise < border) return 0;
    return glm::mix(0.4f, 1.0f, glm::min((noise - border) / (middle - border), 1.0f));
}

float grassAt(const entt::registry& registry, glm::vec3 position) {
    if (position.y > 0.05f) return 0; // he stands on a floor
    float height = highGrass(position);
    if (height == 0) return 0;
    int high = 0; // of 9 points around his feet, so it begins slowly next to a path
    for (int x = -1; x <= 1; ++x)
        for (int z = -1; z <= 1; ++z) high += typeOf(groundAt(registry, position + glm::vec3(x, 0, z) * 0.2f)).high;
    return height * float(high) / 9;
}
