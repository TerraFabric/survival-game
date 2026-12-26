#include "grass.h"
#include <glm/gtc/noise.hpp>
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

std::vector<Vertex> makeGrass(const Image& ground, float size) {
    std::mt19937 random(3);
    std::uniform_int_distribution<int> oneIn(0, 8), extra(0, 3), lean(-1, 1);
    std::uniform_real_distribution<float> tone(0.92f, 1.08f);

    // One pixel of the ground image is one pixel on the screen. Blades start exactly on a pixel
    // and are one wide, so they never fall between two pixels and flicker.
    float pixelX = size / ground.width;
    float pixelZ = size / ground.height;
    float pixelY = pixelX / glm::cos(glm::radians(30.0f)); // the camera's tilt makes upright things look shorter

    std::vector<Vertex> vertices;
    for (int y = 0; y < ground.height; ++y)
        for (int x = 0; x < ground.width; ++x) {
            if (oneIn(random) != 0) continue;
            glm::vec3 color = ground.color(x, y);
            if (color.g <= color.r || color.g <= color.b) continue; // path, puddle or flower

            glm::vec3 root(x * pixelX - size / 2, 0, (y + 1) * pixelZ - size / 2);
            float patch = glm::perlin(glm::vec2(root.x, root.z) * 0.35f); // about -0.7 to 0.7
            int height = 2 + extra(random) + int(glm::max(0.0f, patch) * 6); // in pixels
            int tip = height / 2;
            float sway = height * 0.35f; // tall blades bend further
            glm::vec2 windPoint(root.x, root.z);
            color *= tone(random);

            // The lower part, then a lighter tip that may lean one pixel to a side.
            addUpright(vertices, root, pixelX, (height - tip) * pixelY, color, 0, sway * 0.4f, windPoint);
            root += glm::vec3(lean(random) * pixelX, (height - tip) * pixelY, 0);
            addUpright(vertices, root, pixelX, tip * pixelY, color * 1.12f, sway * 0.4f, sway, windPoint);
        }
    return vertices;
}
