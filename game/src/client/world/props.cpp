#include "props.h"
#include <glm/gtc/constants.hpp>
#include <random>

// A flat triangle, facing away from the point "inside".
static void addTriangle(std::vector<Vertex>& vertices, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 inside, glm::vec3 color) {
    glm::vec3 normal = glm::normalize(glm::cross(b - a, c - a));
    if (glm::dot(normal, a - inside) < 0) normal = -normal;
    for (glm::vec3 corner : {a, b, c}) vertices.push_back({corner, normal, color});
}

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

std::vector<Vertex> makeWindmill() {
    const glm::vec3 wood(0.36f, 0.29f, 0.31f), orange(0.80f, 0.38f, 0.22f), iron(0.20f, 0.19f, 0.25f);
    const float height = windmillHub.y - 0.1f;
    std::vector<Vertex> windmill;

    // The tower: 4 legs that lean together, with rings and crosses between them.
    auto leg = [&](int corner, float up) { // up: 0 at the ground, 1 at the top
        const glm::vec2 corners[] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
        glm::vec2 place = corners[corner % 4] * glm::mix(1.25f, 0.28f, up);
        return glm::vec3(place.x, up * height, place.y);
    };
    const float levels[] = {0.0f, 0.36f, 0.68f, 1.0f};
    for (int i = 0; i < 4; ++i) {
        addBeam(windmill, leg(i, 0), leg(i, 1), 0.15f, wood);
        for (int level = 0; level < 3; ++level) {
            float low = levels[level], high = levels[level + 1];
            addBeam(windmill, leg(i, high), leg(i + 1, high), 0.09f, wood);
            addBeam(windmill, leg(i, low), leg(i + 1, high), 0.06f, wood);
            addBeam(windmill, leg(i + 1, low), leg(i, high), 0.06f, wood);
        }
    }

    addBeam(windmill, windmillHub, windmillHub - glm::vec3(0, 0, 1.6f), 0.14f, iron); // the axle
    addBox(windmill, windmillHub - glm::vec3(0, 0, 1.7f), {0.06f, 0.70f, 0.80f}, orange); // the tail
    return windmill;
}

std::vector<Vertex> makeWindmillWheel() {
    const glm::vec3 orange(0.80f, 0.38f, 0.22f), cream(0.84f, 0.80f, 0.70f), iron(0.20f, 0.19f, 0.25f);
    std::vector<Vertex> wheel;

    // Blades that get wider towards the rim, each tilted a little. The tilt grows with the radius,
    // which keeps a blade flat, so its two triangles always have the same brightness.
    const int blades = 12;
    auto onWheel = [&](float turn, float radius, float forward) { // turn: in blades
        float angle = glm::two_pi<float>() * turn / blades;
        return glm::vec3(glm::cos(angle) * radius, glm::sin(angle) * radius, forward);
    };
    for (int i = 0; i < blades; ++i) {
        glm::vec3 a = onWheel(i + 0.0f, 0.40f, 0.0f), b = onWheel(i + 0.75f, 0.40f, 0.06f);
        glm::vec3 c = onWheel(i + 0.75f, 1.65f, 0.25f), d = onWheel(i + 0.0f, 1.65f, 0.0f);
        glm::vec3 behind(0, 0, -5), color = i % 2 ? cream : orange;
        addTriangle(wheel, a, b, c, behind, color);
        addTriangle(wheel, a, c, d, behind, color);
        addBeam(wheel, onWheel(float(i), 1.10f, 0.22f), onWheel(i + 1.0f, 1.10f, 0.22f), 0.05f, iron);
    }
    addBox(wheel, {0, 0, 0}, {0.36f, 0.36f, 0.40f}, orange);
    return wheel;
}

std::vector<Vertex> makeCrate() {
    const glm::vec3 wood(0.58f, 0.44f, 0.30f);
    std::vector<Vertex> crate;
    addBox(crate, {0, 0.35f, 0}, {0.94f, 0.66f, 0.64f}, wood * 0.8f);
    for (float y : {0.12f, 0.35f, 0.58f})
        addBox(crate, {0, y, 0}, {1.0f, 0.18f, 0.7f}, wood);
    return crate;
}

std::vector<Vertex> makeFence() {
    const glm::vec3 wood(0.50f, 0.42f, 0.34f);
    std::vector<Vertex> fence;
    for (float x : {-2.0f, 0.0f})
        addBox(fence, {x, 0.55f, 0}, {0.16f, 1.10f, 0.16f}, wood);
    for (float y : {0.45f, 0.85f})
        addBox(fence, {0, y, 0.10f}, {4.0f, 0.14f, 0.07f}, wood * 1.15f);
    return fence;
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

std::vector<Vertex> makeBush(glm::vec3 leaves) {
    std::mt19937 random(8);
    std::vector<Vertex> bush;
    addBlob(bush, {0.0f, 0.45f, 0.0f}, {0.85f, 0.65f, 0.70f}, leaves, random);
    addBlob(bush, {-0.7f, 0.30f, 0.2f}, {0.55f, 0.45f, 0.50f}, leaves * 0.92f, random);
    addBlob(bush, {0.7f, 0.32f, 0.15f}, {0.60f, 0.50f, 0.50f}, leaves * 1.06f, random);
    return bush;
}

struct Box {
    glm::vec3 center, size, color;
};

// Simple boxes for now.
std::vector<Vertex> makeItem(ItemId id) {
    std::vector<Box> boxes;
    switch (id) {
    case ItemId::Log:
        boxes = {{{0, 0.15f, 0}, {1.5f, 0.30f, 0.20f}, {0.42f, 0.30f, 0.22f}},
                 {{0, 0.15f, 0}, {1.5f, 0.20f, 0.30f}, {0.42f, 0.30f, 0.22f}},
                 {{0, 0.15f, 0}, {1.52f, 0.18f, 0.18f}, {0.78f, 0.62f, 0.42f}}};
        break;
    case ItemId::Plank: boxes = {{{0, 0.05f, 0}, {1.5f, 0.10f, 0.25f}, {0.72f, 0.55f, 0.36f}}}; break;
    case ItemId::Nails: boxes = {{{0, 0.08f, 0}, {0.25f, 0.16f, 0.20f}, {0.55f, 0.58f, 0.64f}}}; break;
    case ItemId::Food:
        boxes = {{{0, 0.12f, 0}, {0.20f, 0.24f, 0.20f}, {0.75f, 0.30f, 0.24f}},
                 {{0, 0.25f, 0}, {0.20f, 0.03f, 0.20f}, {0.75f, 0.76f, 0.78f}}};
        break;
    case ItemId::Hammer:
        boxes = {{{0, 0.05f, 0}, {0.50f, 0.08f, 0.08f}, {0.60f, 0.42f, 0.26f}},
                 {{0.25f, 0.07f, 0}, {0.12f, 0.14f, 0.32f}, {0.50f, 0.52f, 0.56f}}};
        break;
    case ItemId::Axe:
        boxes = {{{0, 0.05f, 0}, {0.95f, 0.08f, 0.08f}, {0.60f, 0.42f, 0.26f}},
                 {{0.42f, 0.06f, 0.12f}, {0.20f, 0.08f, 0.34f}, {0.58f, 0.60f, 0.64f}}};
        break;
    case ItemId::Jeans: boxes = {{{0, 0.06f, 0}, {0.45f, 0.12f, 0.35f}, {0.25f, 0.35f, 0.55f}}}; break;
    case ItemId::Backpack:
        boxes = {{{0, 0.30f, 0}, {0.45f, 0.60f, 0.28f}, {0.36f, 0.42f, 0.28f}},
                 {{0, 0.20f, 0.17f}, {0.32f, 0.26f, 0.10f}, {0.30f, 0.35f, 0.24f}}};
        break;
    default: break;
    }
    std::vector<Vertex> vertices;
    for (const Box& box : boxes) addBox(vertices, box.center, box.size, box.color);
    return vertices;
}
