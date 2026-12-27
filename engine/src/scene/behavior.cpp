#include "engine/scene/behavior.h"

// Calls this for every behavior that there is now. It can add others, or remove entities.
template <typename Call>
static void forEach(entt::registry& registry, Call call) {
    auto view = registry.view<Behaviors>();
    const std::vector<entt::entity> entities(view.begin(), view.end());
    for (entt::entity entity : entities) {
        for (size_t i = 0;; ++i) {
            const Behaviors* all = registry.valid(entity) ? registry.try_get<Behaviors>(entity) : nullptr;
            if (!all || i >= all->list.size()) break;
            call(*all->list[i]);
        }
    }
}

void updateBehaviors(entt::registry& registry, Particles& particles, const Input& input, float seconds) {
    forEach(registry, [&](Behavior& behavior) {
        behavior.air = &particles;
        behavior.keys = &input;
        if (!behavior.started) behavior.start();
        behavior.started = true;
        behavior.update(seconds);
    });
    forEach(registry, [&](Behavior& behavior) {
        if (behavior.started) behavior.lateUpdate(seconds); // or it was only just added
    });
}
