#include "animation.h"
#include "shared/commands.h"
#include "shared/components.h"
#include "shared/day.h"
#include "shared/placing.h"
#include <engine/animation/animator.h>

void animatePlayers(entt::registry& registry) {
    // How fast the clips go by themselves. Other speeds play them faster or slower, so the feet slide less.
    const float walkClipSpeed = 1.85f, runClipSpeed = 5.75f;

    for (auto [entity, player, animator] : registry.view<Player, Animator>().each()) {
        animator.drawnAt.reset();
        if (player.dead) {
            animator.play("Sleep"); // on his back
            continue;
        }
        if (const entt::entity bed = isAsleep(registry, entity) ? registry.get<Task>(entity).target : entt::entity(entt::null); registry.valid(bed) && registry.all_of<Transform>(bed)) {
            Transform place = registry.get<Transform>(bed);
            place.position.y = surfaceUnder(registry, place.position + glm::vec3(0, 5, 0)); // on top of it
            animator.drawnAt = place;
            animator.play("Sleep");
            continue;
        }
        if (const Vault* vault = registry.try_get<Vault>(entity)) {
            // Jump goes from standing to the highest point, and Jump_Land from there to standing. Both take
            // a third of a second. Change just before the end of the first, or it would start over.
            animator.play(vault->time < 0.31f ? "Jump" : "Jump_Land", 1, 0.1f);
        } else if (const Task* task = registry.try_get<Task>(entity); task && task->kind == Task::Chop && task->grabbing == entt::null && !task->walking && player.speed == 0) {
            // The clip follows the server's time instead of its own, so the blade arrives when the tree shakes.
            const float impact = 0.45f; // where that is in the clip: 0 is the start, 1 the end
            animator.play("Slash", 0, 0.15f);
            animator.time = glm::fract(task->time / glm::max(task->seconds, 0.01f) + impact) * animator.clip->length;
        } else if (player.speed == 0) {
            animator.play("Idle");
        } else if (player.running) {
            animator.play("Run", player.speed / runClipSpeed);
        } else {
            animator.play("Walk", (player.backwards ? -1 : 1) * player.speed / walkClipSpeed); // backwards, the clip does too
        }
    }
}
