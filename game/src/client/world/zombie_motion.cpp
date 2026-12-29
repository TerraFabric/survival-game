#include "zombie_motion.h"
#include "door_leaf.h"
#include "effects.h"
#include "shared/building.h"
#include "shared/components.h"
#include "shared/squares.h"
#include <engine/animation/animator.h>
#include <engine/scene/components.h>
#include <glm/gtc/constants.hpp>

// What we remember about each zombie.
struct ZombieMotion {
    glm::vec3 position; // where it is drawn. It follows the real place a moment later
    float angle;
    int hits;     // that we have seen
    float fallen; // seconds since it died
    entt::entity knocksOn = entt::null; // the door or window in front of it, during an attack
    glm::vec3 door{0};                  // where that is
    bool landed = false;                // this attack
};

void setState(entt::registry& registry, entt::entity entity, const ZombieState& state) {
    Transform& transform = registry.get<Transform>(entity);
    transform.position = state.position;
    transform.angles.y = state.angle;
    Zombie& zombie = registry.get<Zombie>(entity);
    zombie.hits = state.hits;
    zombie.doing = state.doing;
    zombie.time = state.time;
    zombie.speed = state.speed;
}

// Shows what an attack does to a door or window. The server only tells when it breaks.
static void showKnock(entt::registry& registry, Particles& particles, const Zombie& zombie, const Transform& transform, ZombieMotion& motion) {
    if (zombie.doing != Zombie::Attack || zombie.time < zombieAttackLands * typeOf(zombie.id).seconds) {
        motion.landed = false;
        motion.knocksOn = entt::null;
        if (zombie.doing != Zombie::Attack) return;
        const glm::vec3 front(glm::sin(transform.angles.y), 0, glm::cos(transform.angles.y));
        for (float far = 0; far < 0.8f && motion.knocksOn == entt::null; far += 0.1f) motion.knocksOn = closedAt(registry, transform.position + far * front);
        if (motion.knocksOn != entt::null) motion.door = registry.get<Transform>(motion.knocksOn).position;
        return;
    }
    if (motion.knocksOn == entt::null) return;
    const bool isGone = !registry.valid(motion.knocksOn);
    if (isGone || (!motion.landed && registry.all_of<Door>(motion.knocksOn))) doorIsHit(particles, motion.door, isGone);
    if (!isGone && !motion.landed) registry.emplace_or_replace<Shaking>(motion.knocksOn);
    motion.landed = true;
    if (isGone) motion.knocksOn = entt::null;
}

static void follow(Animator& animator, const char* clip, float part) { // the server decides how long it takes
    animator.play(clip, 0, 0.12f);
    animator.time = glm::clamp(part, 0.0f, 0.999f) * animator.clip->length;
}

void animateZombies(entt::registry& registry, Particles& particles, float seconds) {
    const float walkClipSpeed = 1; // units per second, for which the clip was made
    const float longAgo = 100;
    glm::vec3 middle(0); // of the screen
    for (auto [entity, camera, transform] : registry.view<Camera, Transform>().each()) middle = transform.position;
    for (auto [entity, zombie, animator, transform] : registry.view<Zombie, Animator, Transform>().each()) {
        const bool isDead = registry.all_of<Corpse>(entity);
        if (!registry.all_of<ZombieMotion>(entity)) registry.emplace<ZombieMotion>(entity, transform.position, transform.angles.y, zombie.hits, isDead ? longAgo : 0.0f);
        ZombieMotion& motion = registry.get<ZombieMotion>(entity);
        const float amount = 1 - glm::exp(-12 * seconds), half = glm::pi<float>();
        motion.position = glm::mix(motion.position, transform.position, amount);
        motion.angle += amount * (glm::mod(transform.angles.y - motion.angle + half, 2 * half) - half); // the short way around
        animator.drawnAt = Transform{motion.position, {0, motion.angle, 0}};
        animator.hidden = glm::distance(motion.position, middle) > squareSize; // further than a screen shows
        if (zombie.hits > motion.hits) bleeds(particles, motion.position, transform.angles.y + half); // away from who hit it
        motion.hits = zombie.hits;

        zombie.time += seconds; // goes on until the server says it again
        if (!isDead && !animator.hidden) showKnock(registry, particles, zombie, transform, motion);
        if (isDead) {
            motion.fallen += seconds;
            animator.play("Zombie_Fall", 0, 0.12f);
            animator.time = glm::min(motion.fallen, animator.clip->length * 0.999f); // and there it stays
        } else if (zombie.doing == Zombie::Attack) {
            follow(animator, "Zombie_Attack", zombie.time / typeOf(zombie.id).seconds);
        } else if (zombie.doing == Zombie::Stagger) {
            follow(animator, "Zombie_Hit", zombie.time / staggerSeconds);
        } else if (zombie.doing == Zombie::Climb) {
            follow(animator, "Vault_Window", zombie.time / climbSeconds);
        } else if (zombie.doing == Zombie::Rise) {
            follow(animator, "Zombie_Fall", 1 - zombie.time / riseSeconds); // the other way around
        } else if (zombie.doing == Zombie::Walk) {
            animator.play("Zombie_Walk", zombie.speed / walkClipSpeed);
        } else {
            animator.play("Zombie_Idle");
        }
    }
}
