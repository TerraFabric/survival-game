#include "effects.h"
#include "shared/components.h"
#include "shared/grass.h"
#include "shared/ground.h"
#include <engine/scene/components.h>
#include <random>

static glm::vec3 wayOf(float direction) { return {glm::sin(direction), 0, glm::cos(direction)}; }

static Burst leavesOf(glm::vec3 color, int count) {
    Burst burst;
    burst.count = count;
    burst.color = glm::vec4(color * 1.15f, 1);
    burst.shades = 0.3f;
    burst.size = {2, 2};
    burst.seconds = 5;
    burst.gravity = 3; // with this drag, they fall about one unit each second
    burst.drag = 3;
    burst.wind = 0.25f;
    burst.flutter = 1.5f;
    return burst;
}

void treeIsHit(Particles& particles, glm::vec3 tree, float direction, std::optional<glm::vec3> leaves) {
    if (leaves) {
        Burst falling = leavesOf(*leaves, 12);
        falling.position = tree + glm::vec3(0.1f, 2.9f, 0.2f); // in the crown
        falling.positionSpread = {1.4f, 0.7f, 1.2f};
        falling.velocitySpread = {0.8f, 0.5f, 0.8f};
        particles.add(falling);
    }

    Burst chips;
    chips.count = 9;
    chips.position = tree - wayOf(direction) * 0.25f + glm::vec3(0, 0.9f, 0);
    chips.velocity = -wayOf(direction) * 1.6f + glm::vec3(0, 2.2f, 0);
    chips.velocitySpread = {1.1f, 0.9f, 1.1f};
    chips.color = {0.78f, 0.62f, 0.42f, 1};
    chips.size = {2, 1};
    chips.seconds = 1.6f;
    chips.gravity = 9;
    particles.add(chips);
}

void treeLands(Particles& particles, glm::vec3 tree, float direction, std::optional<glm::vec3> leaves) {
    glm::vec3 crown = tree + wayOf(direction) * 3.2f;
    if (leaves) {
        Burst flying = leavesOf(*leaves, 70);
        flying.position = crown + glm::vec3(0, 0.7f, 0);
        flying.positionSpread = {1.3f, 0.5f, 1.3f};
        flying.velocity = {0, 2.5f, 0};
        flying.velocitySpread = {4, 1.5f, 4};
        particles.add(flying);
    }

    Burst dust;
    dust.count = 25;
    dust.position = crown + glm::vec3(0, 0.15f, 0);
    dust.positionSpread = {1.6f, 0.1f, 1.6f};
    dust.velocity = {0, 0.7f, 0};
    dust.velocitySpread = {1.8f, 0.4f, 1.8f};
    dust.color = {0.62f, 0.56f, 0.46f, 0.45f};
    dust.size = {3, 3};
    dust.seconds = 1.1f;
    dust.drag = 2;
    dust.wind = 0.3f;
    particles.add(dust);
}

void glassBreaks(Particles& particles, const Transform& wall, const Block& glass) {
    const float c = glm::abs(glm::cos(wall.angles.y)), s = glm::abs(glm::sin(wall.angles.y));
    Burst pieces;
    pieces.count = int(45 * glass.size.x * glass.size.y);
    pieces.position = wall.position + glm::vec3(0, glass.center.y, 0);
    pieces.positionSpread = {c * glass.size.x / 2, glass.size.y / 2, s * glass.size.x / 2};
    pieces.velocity = {0, 0.5f, 0};
    pieces.velocitySpread = {0.5f + 1.3f * s, 0.8f, 0.5f + 1.3f * c}; // mostly to both sides of the wall
    pieces.color = {0.80f, 0.92f, 0.96f, 0.9f};
    pieces.shades = 0.25f;
    pieces.size = {2, 2};
    pieces.seconds = 2.5f;
    pieces.gravity = 9;
    particles.add(pieces);
}

void doorIsHit(Particles& particles, glm::vec3 door, bool breaks) {
    Burst splinters;
    splinters.count = breaks ? 60 : 6;
    splinters.position = door + glm::vec3(0, 1.3f, 0);
    splinters.positionSpread = {0.4f, breaks ? 1.1f : 0.3f, 0.4f};
    splinters.velocity = {0, 0.8f, 0};
    splinters.velocitySpread = {1.3f, 0.9f, 1.3f};
    splinters.color = {0.50f, 0.36f, 0.23f, 1};
    splinters.shades = 0.2f;
    splinters.size = {breaks ? 3 : 2, 1};
    splinters.seconds = breaks ? 2.5f : 1.2f;
    splinters.gravity = 9;
    particles.add(splinters);
}

void bleeds(Particles& particles, glm::vec3 feet, float direction) {
    Burst drops;
    drops.count = 14;
    drops.position = feet + glm::vec3(0, 1.4f, 0);
    drops.positionSpread = {0.12f, 0.2f, 0.12f};
    drops.velocity = wayOf(direction) * 1.3f + glm::vec3(0, 1.2f, 0);
    drops.velocitySpread = {0.8f, 0.8f, 0.8f};
    drops.color = {0.42f, 0.08f, 0.08f, 1};
    drops.shades = 0.2f;
    drops.size = {2, 1};
    drops.seconds = 1.8f;
    drops.gravity = 9;
    particles.add(drops);
}

// On each player: how many bits of grass he still has to kick up. A part of one waits for the next frame.
struct GrassKicked {
    float bits = 0;
};

void walkThroughGrass(Particles& particles, entt::registry& registry, float seconds) {
    const glm::vec3 usual(0.27f, 0.42f, 0.30f); // the color, where the ground below isn't green
    const float perUnit = 9; // bits for each unit he walks through the highest grass
    for (auto [entity, player, transform] : registry.view<const Player, const Transform>(entt::exclude<Vault>).each()) {
        float deep = player.speed > 0 ? grassAt(registry, transform.position) : 0;
        if (deep == 0) continue;
        GrassKicked& kicked = registry.get_or_emplace<GrassKicked>(entity);
        kicked.bits += perUnit * deep * player.speed * seconds;
        Burst bits;
        bits.count = int(kicked.bits);
        kicked.bits -= float(bits.count);

        bits.position = transform.position + glm::vec3(0, 0.3f, 0);
        bits.positionSpread = {0.3f, 0.15f, 0.3f};
        bits.velocity = {0, 0.8f + 0.3f * player.speed, 0}; // higher when he runs
        bits.velocitySpread = {1, 0.5f, 1};
        glm::vec3 color = groundColor(registry, transform.position);
        bits.color = glm::vec4((isGreen(color) ? color : usual) * 1.25f, 1);
        bits.shades = 0.25f;
        bits.size = {1, 2};
        bits.seconds = 1.3f;
        bits.gravity = 5;
        bits.drag = 2.5f;
        bits.wind = 0.3f;
        bits.flutter = 1;
        particles.add(bits);
    }
}

// A curvy line that the wind draws in the air.
