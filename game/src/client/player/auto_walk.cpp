#include "auto_walk.h"
#include "shared/commands.h"
#include "shared/components.h"
#include "shared/path.h"
#include <engine/scene/components.h>

glm::vec2 AutoWalk::update(entt::registry& registry, entt::entity player, bool run, float seconds) {
    const Task* task = registry.try_get<Task>(player);
    if (!task || !task->walking) {
        walking = false;
        return {0, 0};
    }
    // Look again now and then, because someone can have built something in the way.
    age += seconds;
    if (!walking || age > 0.5f) {
        bool toThing = registry.valid(task->towards) && registry.all_of<Transform>(task->towards);
        auto found = toThing ? findPathTo(registry, player, task->towards) : findPath(registry, player, {task->place.x, 0, task->place.y});
        path.clear();
        if (found) path.assign(found->begin(), found->end());
        walking = true;
        age = 0;
    }

    const Player& speeds = registry.get<Player>(player);
    const glm::vec3 position = registry.get<Transform>(player).position;
    // How far next to a point is good enough. With slow frames he takes larger steps, and would walk back and forth.
    float margin = glm::max(0.08f, 0.6f * seconds * (run ? speeds.runSpeed : speeds.walkSpeed));
    while (!path.empty()) {
        glm::vec2 way(path.front().x - position.x, path.front().z - position.z);
        glm::vec2 keys(glm::abs(way.x) > margin ? glm::sign(way.x) : 0, glm::abs(way.y) > margin ? glm::sign(way.y) : 0);
        if (keys != glm::vec2(0)) return keys;
        path.pop_front();
    }
    return {0, 0};
}
