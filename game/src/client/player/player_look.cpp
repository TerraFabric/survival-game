#include "player_look.h"
#include "client/world/mouse_ray.h"
#include "shared/commands.h"
#include "shared/needs.h"
#include "shared/skills.h"
#include <engine/renderer/sight.h>
#include <engine/scene/components.h>
#include <glm/gtc/constants.hpp>

void PlayerLook::update(float) {
    // The right button does this, unless it does something else where it went down.
    if (input().wasPressed(Key::MouseRight)) looking = !mouse.rightClickTaken;
    looking &= input().isDown(Key::MouseRight);
    wanted.reset();
    if (looking && !registry().all_of<Task>(entity())) // during a Task, he looks at his work
        wanted = angleToMouse().value_or(get<Transform>().angles.y);
}

bool PlayerLook::attacks() const { return wanted && !mouse.overInterface && input().isDown(Key::MouseLeft); }

std::optional<float> PlayerLook::angleToMouse() {
    // Where the mouse is at the height of his chest. On the ground, it would be behind him when it is on his head.
    const float chest = 1.0f;
    MouseRay ray = mouseRay(registry(), input());
    glm::vec3 way = ray.at(chest / ray.toCamera.y) - get<Transform>().position;
    if (glm::length(glm::vec2(way.x, way.z)) < 0.2f) return {};
    return glm::atan(way.x, way.z);
}

// Moves what he can see to where he faces, quickly but not at once. His perception decides how much that is.
void PlayerLook::lateUpdate(float seconds) {
    float angle = get<Transform>().angles.y;
    Sight* sight = registry().try_get<Sight>(entity());
    if (!sight) {
        sight = &registry().emplace<Sight>(entity());
        sight->angle = angle;
    }
    // The first number is for level 0, the second one for the highest level.
    const Skills* skills = registry().try_get<Skills>(entity()); // the server sends them a moment after the world
    float perception = skills ? float((*skills)[perceptionSkill()].level) / maxLevel : 0;
    const float seeing = partLeft(registry(), entity(), Effect::Seeing); // less when he is tired or in a panic
    sight->width = glm::radians(glm::mix(110.0f, 200.0f, perception)) * seeing;
    sight->near = glm::mix(1.5f, 3.5f, perception) * seeing;
    sight->strength = glm::mix(0.75f, 0.45f, perception);

    // The short way around: from half a turn to the left, to half a turn to the right.
    float left = glm::mod(angle - sight->angle + glm::pi<float>(), glm::two_pi<float>()) - glm::pi<float>();
    sight->angle += left * (1 - glm::exp(-20 * seconds));
}
