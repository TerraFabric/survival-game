#include "daylight.h"
#include "shared/day.h"
#include <engine/renderer/sight.h>
#include <engine/scene/components.h>
#include <glm/gtc/constants.hpp>

// The colors at noon are those that the components start with.
void shine(entt::registry& registry, float hour) {
    const float dark = darkness(hour);
    auto near = [&](float when) { return glm::exp(-glm::pow((hour - when) / 0.9f, 2.0f)); }; // 1 at that hour, and soon 0
    const float low = glm::max(near(6.6f), near(19.4f)); // the sun, so its light is orange

    // Both go up on one side and down on the other. The moon starts where the sun went down.
    const float sunrise = 6, sunset = 20;
    const bool day = hour >= sunrise && hour < sunset;
    const float way = day ? (hour - sunrise) / (sunset - sunrise) : glm::fract((hour - sunset) / 24 + 1) * 24 / (24 - sunset + sunrise); // 0 to 1
    const float side = glm::cos(way * glm::pi<float>()) * (day ? 1 : -1);
    const glm::vec3 direction(1.1f * side, 0.55f + 0.65f * glm::sin(way * glm::pi<float>()), 0.35f);

    for (auto [entity, sun] : registry.view<Sun>().each()) {
        const Sun noon;
        sun.direction = direction;
        sun.light = glm::mix(glm::mix(noon.light, {1.15f, 0.82f, 0.58f}, low), {0.30f, 0.38f, 0.58f}, dark);
        sun.shade = glm::mix(glm::mix(noon.shade, {0.46f, 0.44f, 0.58f}, low), {0.17f, 0.22f, 0.37f}, dark);
    }
    for (auto [entity, fog] : registry.view<Fog>().each()) fog.color = glm::mix(Fog().color, {0.05f, 0.08f, 0.17f}, dark);
    for (auto [entity, sight] : registry.view<Sight>().each()) sight.color = glm::mix(Sight().color, {0.03f, 0.05f, 0.10f}, dark);
}

glm::vec3 paperLight(float hour) { return glm::mix(glm::vec3(1), glm::vec3(0.68f, 0.70f, 0.80f), darkness(hour)); }
