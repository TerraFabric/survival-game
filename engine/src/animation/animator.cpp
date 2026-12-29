#include "engine/animation/animator.h"
#include <glm/gtc/matrix_transform.hpp>

void Animator::play(const std::string& name, float newSpeed, float newFadeSeconds) {
    speed = newSpeed;
    if (clip && clip->name == name) return;
    fadeFrom = pose; // empty the first time, so there is nothing to fade from
    fadeSeconds = newFadeSeconds;
    clip = &model->clip(name);
    time = 0;
    sincePlay = 0;
}

void Animator::playOnTop(const std::string& name, const std::string& bone) {
    topWanted = !name.empty();
    if (!topWanted || (topClip && topClip->name == name)) return;
    topClip = &model->clip(name);
    topTime = 0;
    topBones.assign(model->bones.size(), false);
    topBones[model->bone(bone)] = true;
    for (size_t i = 0; i < topBones.size(); ++i) // parents come before their children
        if (int parent = model->bones[i].parent; parent >= 0 && topBones[parent]) topBones[i] = true;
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

glm::vec3 pointOf(const entt::registry& registry, const Attached& attached, glm::vec3 point) {
    const Animator& animator = registry.get<Animator>(attached.to);
    const Transform& transform = animator.drawnAt ? *animator.drawnAt : registry.get<Transform>(attached.to);
    if (animator.matrices.empty()) return transform.position;
    const glm::vec4 onHim = animator.matrices[attached.bone] * attached.place * glm::vec4(point, 1);
    return transform.position + glm::vec3(glm::rotate(glm::mat4(1), transform.angles.y, glm::vec3(0, 1, 0)) * onHim);
}

void animate(entt::registry& registry, float seconds) {
    for (auto [entity, animator] : registry.view<Animator>().each()) {
        if (!animator.clip) continue;

        animator.time += seconds * animator.speed;
        if (animator.clip->length > 0) animator.time = glm::mod(animator.time, animator.clip->length); // start over at the end
        animator.sincePlay += seconds;
        const float topSeconds = 0.25f; // to raise the arm, or to let it go
        animator.topAmount = glm::clamp(animator.topAmount + (animator.topWanted ? 1 : -1) * seconds / topSeconds, 0.0f, 1.0f);
        if (animator.topClip) animator.topTime = glm::mod(animator.topTime + seconds, glm::max(animator.topClip->length, 0.01f));
        animator.sincePose += seconds;

        if (animator.hidden && !animator.matrices.empty()) continue; // nobody sees the pose
        if (animator.posesPerSecond > 0) { // time always moves on, but the pose only changes a few times per second
            const float poseSeconds = 1 / animator.posesPerSecond;
            if (animator.sincePose < poseSeconds && !animator.pose.empty()) continue;
            animator.sincePose = glm::mod(animator.sincePose, poseSeconds);
        }

        animator.pose = animator.model->sample(*animator.clip, animator.time);
        if (!animator.fadeFrom.empty() && animator.sincePlay < animator.fadeSeconds)
            animator.pose = blend(animator.fadeFrom, animator.pose, glm::smoothstep(0.0f, animator.fadeSeconds, animator.sincePlay));
        // The first clip goes on below, so a fade between two clips never sees the second one.
        Pose shown = animator.pose;
        if (animator.topClip && animator.topAmount > 0) {
            const Pose top = blend(animator.pose, animator.model->sample(*animator.topClip, animator.topTime), animator.topAmount);
            for (size_t i = 0; i < shown.size(); ++i)
                if (animator.topBones[i]) shown[i] = top[i];
        }
        animator.matrices = animator.model->matrices(shown);
    }
}
