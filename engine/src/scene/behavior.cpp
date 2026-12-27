#include "engine/scene/behavior.h"

void updateBehaviors(entt::registry& registry, Particles& particles, float seconds) {
    // A behavior can add others while we are here, so first write down which there are.
    auto view = registry.view<Behaviors>();
    const std::vector<entt::entity> entities(view.begin(), view.end());
    for (entt::entity entity : entities) {
        for (size_t i = 0;; ++i) {
            const Behaviors* all = registry.valid(entity) ? registry.try_get<Behaviors>(entity) : nullptr; // another one can have removed it
            if (!all || i >= all->list.size()) break;
            Behavior& behavior = *all->list[i];
            behavior.world = &registry;
            behavior.air = &particles;
            behavior.self = entity;
            if (!behavior.started) behavior.start();
            behavior.started = true;
            behavior.update(seconds);
        }
    }
}
