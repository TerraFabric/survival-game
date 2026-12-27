#include "engine/renderer/particles.h"
#include <glm/gtc/constants.hpp>

void Particles::add(const Burst& burst) {
    const size_t most = 4000; // then new ones are left out, so the game can't become slow
    std::uniform_real_distribution<float> side(-1, 1);
    auto around = [&] { return glm::vec3(side(random), side(random), side(random)); };
    for (int i = 0; i < burst.count && list.size() < most; ++i) {
        Particle particle{};
        particle.position = burst.position + around() * burst.positionSpread;
        particle.velocity = burst.velocity + around() * burst.velocitySpread;
        particle.color = glm::vec4(glm::vec3(burst.color) * (1 + side(random) * burst.shades), burst.color.a);
        particle.size = burst.size;
        particle.gravity = burst.gravity;
        particle.drag = burst.drag;
        particle.wind = burst.wind;
        particle.flutter = burst.flutter;
        particle.fadeIn = burst.fadeIn;
        particle.glows = burst.glows;
        particle.phase = side(random) * glm::pi<float>();
        particle.seconds = burst.seconds * (1 + burst.secondsSpread * side(random));
        list.push_back(particle);
    }
}

void Particles::update(float seconds, const Wind& wind) {
    const float ground = 0.03f; // a bit above it, or the ground would hide them
    for (Particle& particle : list) {
        particle.age += seconds;
        float left = particle.seconds - particle.age, fadeOut = 0.25f * particle.seconds;
        particle.solid = glm::clamp(left / fadeOut, 0.0f, 1.0f);
        if (particle.fadeIn > 0) particle.solid *= glm::min(particle.age / particle.fadeIn, 1.0f);
        if (particle.gravity > 0 && particle.position.y <= ground) continue; // it lies on the ground

        // The air pulls everything towards its own speed: 0, or the speed of the wind.
        glm::vec3 air = windSpeed(wind, particle.position) * particle.wind;
        air.x += particle.flutter * glm::sin(particle.age * 5 + particle.phase);
        particle.velocity += (air - particle.velocity) * glm::min(particle.drag * seconds, 1.0f);
        particle.velocity.y -= particle.gravity * seconds;
        particle.position += particle.velocity * seconds;
        if (particle.gravity > 0) particle.position.y = glm::max(particle.position.y, ground);
    }
    std::erase_if(list, [](const Particle& particle) { return particle.age >= particle.seconds; });
}
