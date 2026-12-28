#include "animation.h"
#include "shared/commands.h"
#include "shared/components.h"
#include "shared/day.h"
#include "shared/items.h"
#include "shared/placing.h"
#include <engine/animation/animator.h>
#include <glm/gtc/constants.hpp>

// On each player: what we have to remember about how he moves.
struct Gait {
    glm::vec3 position; // in the frame before
    float angle;        // where he is drawn facing. The rules turn him at once, and this follows quickly
    int direction = 0;  // where he steps, compared to where he faces: in eighths of a turn to the left
    bool stepping = false;
    float workTime = 0; // of his Task, in seconds
};

// The short way around: from half a turn to the right, to half a turn to the left.
static float shortWay(float angle) { return glm::mod(angle + glm::pi<float>(), glm::two_pi<float>()) - glm::pi<float>(); }

// Plays a clip with steps. The feet go on where they were in the clip before it, so he never starts a step again halfway.
static void step(Animator& animator, Gait& gait, const char* clip, float speed) {
    const Clip* before = animator.clip;
    const float standing = 0.25f; // the part of each clip where one foot passes the other, which is closest to standing
    const float part = gait.stepping ? animator.time / before->length : standing;
    animator.play(clip, speed, 0.2f);
    if (animator.clip != before) animator.time = part * animator.clip->length;
    gait.stepping = true;
}

static void walk(Animator& animator, Gait& gait, const Player& player, const Transform& transform) {
    // For which speed each clip was made, in units per second. At another speed it plays faster or slower, so the feet don't slide.
    const float walkClipSpeed = 2, runClipSpeed = 4, stepClipSpeed = 1.1f;
    const float slow = 1.4f, fastestStep = 1.7f; // he only goes faster than this to where he faces

    const glm::vec3 moved = transform.position - gait.position;
    if (glm::length(glm::vec2(moved.x, moved.z)) > 0.0001f) {
        const float eighth = glm::two_pi<float>() / 8;
        const float way = shortWay(glm::atan(moved.x, moved.z) - transform.angles.y);
        // It has to be clearly another direction, or he would go back and forth between two of them.
        if (glm::abs(shortWay(way - float(gait.direction) * eighth)) > 0.65f * eighth) gait.direction = (int(glm::round(way / eighth)) + 8) % 8;
    }
    static const char* const steps[] = {"Step_Front", "Step_Front_Left", "Step_Left", "Step_Back_Left", "Step_Back", "Step_Back_Right", "Step_Right", "Step_Front_Right"};
    if (player.running) step(animator, gait, "Run", player.speed / runClipSpeed);
    else if (player.speed > fastestStep || (gait.direction == 0 && player.speed > slow)) step(animator, gait, "Walk", player.speed / walkClipSpeed);
    else step(animator, gait, steps[gait.direction], player.speed / stepClipSpeed);
}

// The clip for a Task. The ones that follow its time are at their end when it is done, such as when his hand is at the item.
struct WorkClip {
    const char* name;
    bool followsTime = false;
    float hitsAt = 0; // for one that goes around: the part of the clip where the Task is done, such as when the axe is in the tree
};

static WorkClip clipFor(const entt::registry& registry, entt::entity player, const Task& task) {
    const WorkClip fromGround{"Reach_Down", true}, fromBag{"Rummage"}, fromPlace{"Gather"};
    auto taking = [&](entt::entity item) {
        if (!registry.valid(item) || isCarried(registry, player, item)) return fromBag;
        return registry.all_of<Transform>(item) ? fromGround : fromPlace; // or it is in a chest
    };
    if (task.grabbing != entt::null) return taking(task.grabbing);
    switch (task.kind) {
    case Task::Chop: return {"Slash", true, 0.45f};
    case Task::Craft: return {"Craft"};
    case Task::Build:
    case Task::TakeApart: return {"Hammer"};
    case Task::Read: return {"Read"};
    case Task::Eat: return {"Eat"};
    case Task::Treat:
    case Task::TakeOff: return {"Treat"};
    case Task::Light: return registry.valid(task.target) && isCarried(registry, player, task.target) ? WorkClip{"Craft"} : fromPlace;
    case Task::Pick:
    case Task::Fuel:
    case Task::Deliver: return fromPlace;
    case Task::Move: return taking(task.target);
    case Task::Place: return fromGround;
    default: return {"Idle"};
    }
}

static void work(Animator& animator, Gait& gait, const WorkClip& clip, const Task& task, float seconds) {
    animator.play(clip.name, clip.followsTime ? 0.0f : 1.0f, 0.2f);
    // The server only says how far he is 20 times per second. Go on by ourselves, and stay close to that.
    gait.workTime += seconds;
    const float off = task.time - gait.workTime;
    gait.workTime += glm::abs(off) > 0.2f ? off : off * (1 - glm::exp(-5 * seconds));
    if (!clip.followsTime) return;
    const float part = gait.workTime / glm::max(task.seconds, 0.01f);
    // One that goes around may not stop at its end, and the other one may not start again.
    animator.time = (clip.hitsAt > 0 ? glm::fract(part + clip.hitsAt) : glm::clamp(part, 0.0f, 0.999f)) * animator.clip->length;
}

void animatePlayers(entt::registry& registry, float seconds) {
    for (auto [entity, player, animator, transform] : registry.view<Player, Animator, Transform>().each()) {
        if (!registry.all_of<Gait>(entity)) registry.emplace<Gait>(entity, transform.position, transform.angles.y);
        Gait& gait = registry.get<Gait>(entity);
        const float turning = 14; // higher turns him faster. This is most of a half turn in a sixth of a second
        gait.angle += shortWay(transform.angles.y - gait.angle) * (1 - glm::exp(-turning * seconds));
        animator.drawnAt = Transform{transform.position, {0, gait.angle, 0}};
        animator.hidden = player.dead; // his body is something of its own then

        const Task* task = registry.try_get<Task>(entity);
        const Vault* vault = registry.try_get<Vault>(entity);
        const bool walks = !vault && player.speed > 0;
        if (const entt::entity bed = isAsleep(registry, entity) ? task->target : entt::entity(entt::null); registry.valid(bed) && registry.all_of<Transform>(bed)) {
            Transform place = registry.get<Transform>(bed);
            place.position.y = surfaceUnder(registry, place.position + glm::vec3(0, 1.5f, 0)); // on top of it
            animator.drawnAt = place;
            animator.play("Sleep");
        } else if (vault) {
            animator.play(vault->low ? "Vault_Window" : "Vault", 0, 0.12f);
            animator.time = glm::min(vault->time, animator.clip->length * 0.999f); // the rules move him, so the clip follows their time
        } else if (walks) {
            walk(animator, gait, player, transform);
        } else if (task && !task->walking) {
            work(animator, gait, clipFor(registry, entity, *task), *task, seconds);
        } else {
            animator.play("Idle");
        }
        if (!walks) gait.stepping = false;
        gait.position = transform.position;
    }
}
