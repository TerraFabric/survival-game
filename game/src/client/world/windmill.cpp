#include "windmill.h"
#include "cutaway.h"
#include <engine/renderer/mesh.h>
#include <engine/scene/components.h>
#include <glm/gtc/matrix_transform.hpp>

static const glm::vec3 hub(0, 4.9f, 0.55f); // where the wheel goes on the tower

void Windmill::start() {
    wheel = registry().create();
    registry().emplace<Transform>(wheel);
    registry().emplace<Model>(wheel, &wheelMesh);
    registry().emplace<PartOf>(wheel, entity());
}

void Windmill::update(float seconds) {
    const float speed = 0.8f; // radians per second
    const Transform& tower = get<Transform>(); // it can move in the map editor
    const glm::mat4 turn = glm::rotate(glm::mat4(1), tower.angles.y, glm::vec3(0, 1, 0)); // the tower is turned, so the hub is too
    Transform& place = registry().get<Transform>(wheel);
    place.position = tower.position + glm::vec3(turn * glm::vec4(hub, 1));
    place.angles = {0, tower.angles.y, place.angles.z + speed * seconds};

    for (auto [windEntity, wind] : registry().view<const Wind>().each()) {
        addLines(wind, seconds);
        for (WindLine& line : lines) move(line, wind, seconds);
    }
    std::erase_if(lines, [](const WindLine& line) { return line.walked > line.length; }); // the trail fades by itself
}

void Windmill::addLines(const Wind& wind, float seconds) {
    const float perSecond = 1.4f;
    std::uniform_real_distribution<float> side(-1, 1);
    // How many times the clock passed a step in this frame, so it is the same with any frame rate.
    const int count = int(wind.time * perSecond) - int((wind.time - seconds) * perSecond);
    for (int i = 0; i < count; ++i) {
        WindLine line{};
        line.position = get<Transform>().position + glm::vec3(-4 + side(random), hub.y - 0.5f + 2 * side(random), 1 + side(random));
        line.wave = 3 * side(random);
        line.length = 9 + 2 * side(random);
        lines.push_back(line);
    }
}

void Windmill::move(WindLine& line, const Wind& wind, float seconds) {
    const float step = 1 / 17.0f; // units, about one pixel of the picture
    const float curvy = 0.6f;     // how steep the wave gets, in radians
    glm::vec3 air = windSpeed(wind, line.position);
    float speed = glm::length(air);
    if (speed < 0.01f) return;
    glm::vec3 forward = air / speed;

    Burst dot;
    dot.count = 1;
    dot.shades = 0;
    dot.size = {1, 1};
    dot.seconds = 1.1f;
    dot.secondsSpread = 0; // or the trail would get holes
    // In steps of the same length, so the shape is the same with any frame rate.
    for (line.ahead += 1.7f * speed * seconds; line.ahead >= step; line.ahead -= step) {
        line.walked += step;
        float angle = curvy * glm::sin(line.walked * 1.3f + line.wave);
        line.position += (forward * glm::cos(angle) + glm::vec3(0, glm::sin(angle), 0)) * step;

        dot.position = line.position;
        dot.color = {0.95f, 0.98f, 1.0f, 0.6f * glm::clamp(glm::min(line.walked, line.length - line.walked) / 1.5f, 0.0f, 1.0f)}; // thin at both ends
        particles().add(dot);
    }
}
