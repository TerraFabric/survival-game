#include "animation.h"
#include "shared/components.h"
#include <engine/animation/animator.h>

void animatePlayers(entt::registry& registry, float blend) {
    // How fast the clips go by themselves. Other speeds play them faster or slower, so the feet slide less.
    const float walkClipSpeed = 1.6f, runClipSpeed = 5;

    for (auto [entity, player, animator] : registry.view<Player, Animator>().each()) {
        if (const Vault* vault = registry.try_get<Vault>(entity)) {
            // Jump goes from standing to the highest point, and Jump_Land from there to standing. Both take
            // a third of a second. Change just before the end of the first, or it would start over.
            float shown = vault->time - (1 - blend) * tickSeconds; // we draw a bit in the past
            animator.play(shown < 0.31f ? "Jump" : "Jump_Land", 1, 0.1f);
        } else if (player.speed == 0) {
            animator.play("Idle");
        } else if (player.running) {
            animator.play("Run", player.speed / runClipSpeed);
        } else {
            animator.play("Walk", player.speed / walkClipSpeed);
        }
    }
}
