#include "props.h"
#include <glm/gtc/constants.hpp>
#include <random>

// A long thin box between two points.
static void addBeam(std::vector<Vertex>& vertices, glm::vec3 from, glm::vec3 to, float thickness, glm::vec3 color) {
    glm::vec3 z = glm::normalize(to - from);
    glm::vec3 x = glm::normalize(glm::cross(glm::abs(z.y) > 0.9f ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0), z));
    glm::mat3 turn(x, glm::cross(z, x), z);

    std::vector<Vertex> box;
    addBox(box, {0, 0, 0}, {thickness, thickness, glm::distance(from, to)}, color);
    for (Vertex& vertex : box)
        vertices.push_back({(from + to) * 0.5f + turn * vertex.position, turn * vertex.normal, vertex.color});
}

// The normal of a round clump at this place. It points a bit up too. Leaves share it, so the light
// falls on the clump as a whole, and the edge lines don't draw around every leaf.
static glm::vec3 clumpNormal(glm::vec3 position, glm::vec3 center, glm::vec3 radius) {
    return glm::normalize(glm::normalize((position - center) / radius) + glm::vec3(0, 0.7f, 0));
}

// Covers a clump with small leaves, 3 to 7 pixels each, in several close shades.
// They stick out here and there, which makes the outline ragged.
static void addLeaves(std::vector<Vertex>& vertices, glm::vec3 center, glm::vec3 radius, glm::vec3 color, std::mt19937& random) {
    const glm::vec3 shades[] = {color * 0.80f, color * 0.90f, color,
                                color * 1.08f, color * glm::vec3(1.20f, 1.16f, 1.0f)};
    std::uniform_real_distribution<float> any(-1, 1), height(0.90f, 1.20f), size(0.08f, 0.20f), sway(0.6f, 1.8f);
    std::discrete_distribution<int> shade({3, 4, 4, 3, 1});
    auto direction = [&] { return glm::normalize(glm::vec3(any(random), any(random), any(random)) + 0.001f); };

    float area = 4 * glm::pi<float>() * (radius.x * radius.y + radius.y * radius.z + radius.x * radius.z) / 3;
    for (int i = 0; i < int(area * 22); ++i) {
        glm::vec3 middle = center + radius * direction() * height(random);
        glm::vec3 normal = clumpNormal(middle, center, radius);
        glm::vec3 a = direction(), b = glm::normalize(glm::cross(a, direction()));
        a *= size(random), b *= size(random);
        glm::vec3 leaf = shades[shade(random)];
        float leafSway = sway(random); // not all the same, or the whole clump jumps at once
        for (glm::vec3 corner : {-a - b, a - b, a + b, -a - b, a + b, b - a})
            vertices.push_back({middle + corner, normal, leaf, leafSway, {middle.x, middle.z}});
    }
}

// A clump of leaves: a dark lumpy ball, with leaves all over it.
static void addBlob(std::vector<Vertex>& vertices, glm::vec3 center, glm::vec3 radius, glm::vec3 color, std::mt19937& random) {
    const int rings = 4, sides = 7;
    std::uniform_real_distribution<float> lump(0.82f, 1.12f), tone(0.90f, 1.10f);

    glm::vec3 points[rings + 1][sides];
    for (int ring = 0; ring <= rings; ++ring) {
        float down = glm::pi<float>() * ring / rings;
        float size = lump(random); // the top and bottom are a single point
        for (int side = 0; side < sides; ++side) {
            float around = glm::two_pi<float>() * side / sides;
            if (ring > 0 && ring < rings) size = lump(random);
            points[ring][side] = center + radius * size * glm::vec3(glm::sin(down) * glm::cos(around), glm::cos(down), glm::sin(down) * glm::sin(around));
        }
    }
    std::vector<Vertex> triangles;
    for (int ring = 0; ring < rings; ++ring)
        for (int side = 0; side < sides; ++side) {
            int next = (side + 1) % sides;
            glm::vec3 shade = color * 0.85f * tone(random);
            if (ring > 0) triangles.insert(triangles.end(), {{points[ring][side], {}, shade}, {points[ring][next], {}, shade}, {points[ring + 1][side], {}, shade}});
            if (ring < rings - 1) triangles.insert(triangles.end(), {{points[ring][next], {}, shade}, {points[ring + 1][next], {}, shade}, {points[ring + 1][side], {}, shade}});
        }
    for (Vertex& vertex : triangles) {
        vertex.normal = clumpNormal(vertex.position, center, radius);
        vertices.push_back(vertex);
    }
    addLeaves(vertices, center, radius, color, random);
}

std::vector<Vertex> makeTree(glm::vec3 leaves) {
    std::mt19937 random(5);
    std::vector<Vertex> tree;
    addBeam(tree, {0, 0, 0}, {0.15f, 2.6f, 0}, 0.34f, {0.30f, 0.23f, 0.22f});
    addBlob(tree, {0.1f, 3.3f, 0.0f}, {1.45f, 1.15f, 1.35f}, leaves, random);
    addBlob(tree, {-0.8f, 2.7f, 0.4f}, {0.95f, 0.75f, 0.90f}, leaves * 0.92f, random);
    addBlob(tree, {0.95f, 2.75f, 0.3f}, {0.90f, 0.75f, 0.90f}, leaves * 0.96f, random);
    addBlob(tree, {0.15f, 4.3f, -0.1f}, {0.90f, 0.80f, 0.85f}, leaves * 1.05f, random);
    return tree;
}

std::vector<Vertex> makeStump() {
    std::vector<Vertex> stump;
    addBeam(stump, {0, 0, 0}, {0.02f, 0.34f, 0}, 0.36f, {0.30f, 0.23f, 0.22f});
    addBox(stump, {0.02f, 0.35f, 0}, {0.30f, 0.03f, 0.30f}, {0.72f, 0.56f, 0.38f});
    return stump;
}

std::vector<Vertex> makeBush(glm::vec3 leaves) {
    std::mt19937 random(8);
    std::vector<Vertex> bush;
    addBlob(bush, {0.0f, 0.45f, 0.0f}, {0.85f, 0.65f, 0.70f}, leaves, random);
    addBlob(bush, {-0.7f, 0.30f, 0.2f}, {0.55f, 0.45f, 0.50f}, leaves * 0.92f, random);
    addBlob(bush, {0.7f, 0.32f, 0.15f}, {0.60f, 0.50f, 0.50f}, leaves * 1.06f, random);
    return bush;
}

std::vector<Vertex> makeShape(const std::vector<Box>& shape) {
    std::vector<Vertex> vertices;
    for (const Box& box : shape) addBox(vertices, box.center, box.size, box.color);
    return vertices;
}
