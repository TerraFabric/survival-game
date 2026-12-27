#include "engine/animation/animator.h"

void Animator::play(const std::string& name, float newSpeed, float newFadeSeconds) {
    speed = newSpeed;
    if (clip && clip->name == name) return;
    fadeFrom = pose; // empty the first time, so there is nothing to fade from
    fadeSeconds = newFadeSeconds;
    clip = &model->clip(name);
    time = 0;
    sincePlay = 0;
}

// A pose between two others: 0 is the first, 1 is the second.
static Pose blend(const Pose& from, const Pose& to, float amount) {
    Pose result = to;
    for (size_t i = 0; i < to.size(); ++i) {
        result[i].position = glm::mix(from[i].position, to[i].position, amount);
        result[i].rotation = glm::slerp(from[i].rotation, to[i].rotation, amount);
        result[i].scale = glm::mix(from[i].scale, to[i].scale, amount);
    }
    return result;
}

void animate(entt::registry& registry, float seconds) {
    for (auto [entity, animator] : registry.view<Animator>().each()) {
        if (!animator.clip) continue;

        animator.time += seconds * animator.speed;
        if (animator.clip->length > 0) animator.time = glm::mod(animator.time, animator.clip->length); // start over at the end
        animator.sincePlay += seconds;
        animator.sincePose += seconds;

        // Time always moves on, but the pose only changes a few times per second.
        float poseSeconds = 1 / animator.posesPerSecond;
        if (animator.sincePose < poseSeconds && !animator.pose.empty()) continue;
        animator.sincePose = glm::mod(animator.sincePose, poseSeconds);

        animator.pose = animator.model->sample(*animator.clip, animator.time);
        if (!animator.fadeFrom.empty() && animator.sincePlay < animator.fadeSeconds)
            animator.pose = blend(animator.fadeFrom, animator.pose, animator.sincePlay / animator.fadeSeconds);
        animator.matrices = animator.model->matrices(animator.pose);
    }
}
