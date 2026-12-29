#include "lamp_glow.h"
#include "shared/day.h"
#include "shared/lamps.h"
#include <engine/animation/animator.h>
#include <engine/renderer/renderer.h>

// On each lamp with open flames: how many particles it still has to make. A part of one waits for the next frame.
struct Flames {
    float bits = 0, smoke = 0, sparks = 0;
};

static int takeWhole(float& amount, float more) {
    amount += more;
    const int whole = int(amount);
    amount -= float(whole);
    return whole;
}

// The shared code only knows about where a held one is, and here we see the hand.
static glm::vec3 placeOf(const entt::registry& registry, const Burning& burning) {
    const Attached* attached = registry.try_get<Attached>(burning.lamp);
    if (burning.holder == entt::null || !attached || !registry.valid(attached->to)) return burning.position;
    return pointOf(registry, *attached, lampTypeOf(registry, burning.lamp)->at);
}

static void addFlames(Particles& particles, Flames& flames, glm::vec3 position, float width, float seconds) {
    Burst fire;
    fire.position = position;
    fire.positionSpread = {width / 2, 0.02f, width / 2};
    fire.velocity = {0, 0.7f + 1.2f * width, 0};
    fire.velocitySpread = {0.12f, 0.3f, 0.12f};
    fire.shades = 0.1f;
    fire.seconds = 0.45f;
    fire.secondsSpread = 0.4f;
    fire.drag = 1;
    fire.wind = 0.25f;
    fire.glows = true;
    Burst inside = fire; // brighter and shorter, in the middle of the others
    fire.count = takeWhole(flames.bits, (20 + 110 * width) * seconds);
    fire.color = {0.95f, 0.42f, 0.12f, 0.9f};
    fire.size = {2, 3};
    particles.add(fire);
    inside.count = fire.count;
    inside.positionSpread *= 0.6f;
    inside.color = {1, 0.85f, 0.40f, 1};
    inside.size = {2, 2};
    inside.seconds = 0.28f;
    particles.add(inside);

    Burst sparks = fire;
    sparks.count = takeWhole(flames.sparks, (0.8f + 10 * width) * seconds);
    sparks.velocity.y = 1.6f;
    sparks.velocitySpread = {0.4f, 0.5f, 0.4f};
    sparks.color = {1, 0.65f, 0.25f, 1};
    sparks.size = {1, 1};
    sparks.seconds = 1.3f;
    sparks.wind = 0.5f;
    sparks.flutter = 1;
    particles.add(sparks);

    Burst smoke;
    smoke.count = takeWhole(flames.smoke, (1 + 18 * width) * seconds);
    smoke.position = position + glm::vec3(0, 0.4f + width, 0);
    smoke.positionSpread = {width / 2, 0.1f, width / 2};
    smoke.velocity = {0, 0.9f, 0};
    smoke.velocitySpread = {0.1f, 0.2f, 0.1f};
    smoke.color = {0.42f, 0.41f, 0.42f, 0.35f};
    smoke.size = {3, 3};
    smoke.seconds = 2.4f;
    smoke.drag = 0.4f;
    smoke.wind = 0.4f;
    smoke.flutter = 0.3f;
    smoke.fadeIn = 0.4f;
    particles.add(smoke);
}

void burn(entt::registry& registry, Particles& particles, float hour, float seconds) {
    switchLamps(registry, hour);
    const float passed = seconds * (isEveryoneAsleep(registry) ? sleepSpeed : 1);
    for (const Burning& burning : burningLamps(registry)) {
        const LampType& type = *lampTypeOf(registry, burning.lamp);
        Lamp& lamp = registry.get<Lamp>(burning.lamp); // the server only tells us when one is lit or goes out, so count down ourselves
        lamp.left = glm::max(lamp.left - passed, 0.0f);
        if (type.fire == 0 || (burning.holder != entt::null && !registry.all_of<Attached>(burning.lamp))) continue; // such as when he sleeps
        addFlames(particles, registry.get_or_emplace<Flames>(burning.lamp), placeOf(registry, burning), type.fire, seconds);
    }
}

// Jumps to another value a few times per second, which looks like hand-drawn pixel art.
static float flicker(entt::entity lamp, float time) {
    const float step = glm::floor(time * 9) + 37 * float(entt::to_integral(lamp) % 100);
    return glm::fract(glm::sin(step * 12.9898f) * 43758.5f); // 0 to 1, and no two of them seem related
}

void drawLampLight(Renderer& renderer, const entt::registry& registry, float time) {
    for (const Burning& burning : burningLamps(registry)) {
        const LampType& type = *lampTypeOf(registry, burning.lamp);
        const float weaker = (type.fire > 0 ? 0.10f : type.atNight ? 0 : 0.03f) * flicker(burning.lamp, time); // behind glass it burns calmly, and electric light not at all
        renderer.drawLight(placeOf(registry, burning), type.color * (1 - weaker), type.radius * (1 - 0.5f * weaker));
    }
}
