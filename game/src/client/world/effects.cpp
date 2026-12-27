#include "effects.h"
#include "props.h"
#include "shared/components.h"
#include "shared/grass.h"
#include <engine/scene/components.h>

static glm::vec3 wayOf(float direction) { return {glm::sin(direction), 0, glm::cos(direction)}; }

static Burst leaves(int count) {
    Burst burst;
    burst.count = count;
    burst.color = glm::vec4(treeLeaves * 1.15f, 1);
    burst.shades = 0.3f;
    burst.size = {2, 2};
    burst.seconds = 5;
    burst.gravity = 3; // with this drag, they fall about one unit each second
    burst.drag = 3;
    burst.wind = 0.25f;
    burst.flutter = 1.5f;
    return burst;
}

void treeIsHit(Particles& particles, glm::vec3 tree, float direction) {
    Burst falling = leaves(12);
    falling.position = tree + glm::vec3(0.1f, 2.9f, 0.2f); // in the crown
    falling.positionSpread = {1.4f, 0.7f, 1.2f};
    falling.velocitySpread = {0.8f, 0.5f, 0.8f};
    particles.add(falling);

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

void treeLands(Particles& particles, glm::vec3 tree, float direction) {
    glm::vec3 crown = tree + wayOf(direction) * 3.2f;
    Burst flying = leaves(70);
    flying.position = crown + glm::vec3(0, 0.7f, 0);
    flying.positionSpread = {1.3f, 0.5f, 1.3f};
    flying.velocity = {0, 2.5f, 0};
    flying.velocitySpread = {4, 1.5f, 4};
    particles.add(flying);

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

// On each player: how many bits of grass he still has to kick up. A part of one waits for the next frame.
struct GrassKicked {
    float bits = 0;
};

void walkThroughGrass(Particles& particles, entt::registry& registry, float seconds) {
    const float perUnit = 9; // bits for each unit he walks through the highest grass
    for (auto [entity, player, transform] : registry.view<const Player, const Transform>(entt::exclude<Vault>).each()) {
        float deep = player.speed > 0 ? grassAt(transform.position) : 0;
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
        glm::vec3 color = groundColor(transform.position);
        bits.color = glm::vec4((isGreen(color) ? color : treeLeaves) * 1.25f, 1);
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

void blowAroundWindmills(Particles& particles, const entt::registry& registry, float seconds) {
    const float perSecond = 9;
    for (auto [windEntity, wind] : registry.view<const Wind>().each()) {
        // How many times the clock passed a step in this frame, so it is the same with any frame rate.
        int count = int(wind.time * perSecond) - int((wind.time - seconds) * perSecond);
        if (count <= 0) continue;
        for (auto [entity, transform, prop] : registry.view<const Transform, const Prop>().each()) {
            if (prop.kind != Prop::Windmill) continue;
            Burst streaks;
            streaks.count = count;
            streaks.position = transform.position + glm::vec3(-2.5f, windmillHub.y - 0.6f, 0.8f); // the wind carries them past the wheel
            streaks.positionSpread = {2.5f, 2.4f, 1.6f};
            streaks.velocity = {2.5f, 0, 1};
            streaks.color = {0.95f, 0.98f, 1.0f, 0.4f};
            streaks.shades = 0;
            streaks.size = {9, 1};
            streaks.seconds = 1.8f;
            streaks.drag = 3;
            streaks.wind = 1;
            streaks.fadeIn = 0.4f;
            particles.add(streaks);
        }
    }
}
