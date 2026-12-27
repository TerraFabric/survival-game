#include "day.h"
#include "building.h"
#include "commands.h"
#include "components.h"
#include "items.h"
#include "needs.h"
#include <cmath>
#include <glm/glm.hpp>

float hourOf(double days) { return float((days - std::floor(days)) * 24); }

float darkness(float hour) { return 1 - glm::smoothstep(5.0f, 7.0f, hour) * (1 - glm::smoothstep(19.0f, 21.0f, hour)); }

std::string sleepProblem(const entt::registry& registry, entt::entity player, entt::entity bed) {
    const Condition* condition = registry.try_get<Condition>(player);
    if (condition && condition->needs[int(tirednessNeed())] <= 0) return "You are wide awake";
    for (auto [other, task] : registry.view<Task>().each())
        if (other != player && task.target == bed && isAsleep(registry, other)) return "Someone is sleeping in it";
    return isInReach(registry, player, bed) ? "" : "Too far away";
}

bool isAsleep(const entt::registry& registry, entt::entity player) {
    const Task* task = registry.try_get<Task>(player);
    return task && task->kind == Task::Sleep && !task->walking && task->grabbing == entt::null;
}

bool isEveryoneAsleep(const entt::registry& registry) {
    bool someone = false;
    for (auto [entity, player] : registry.view<Player>().each()) {
        if (player.dead) continue;
        if (!isAsleep(registry, entity)) return false;
        someone = true;
    }
    return someone;
}
