#pragma once
#include "engine/animation/animated_model.h"
#include <entt/entt.hpp>

// A component that draws an AnimatedModel and plays its clips.
struct Animator {
    const AnimatedModel* model; // owned by the scene
    float posesPerSecond = 10;  // low looks like hand-drawn pixel art, 60 looks smooth
    bool silhouette = false;    // shows the parts behind other things as a flat color

    // Call it as often as you like: a clip that is already playing just goes on.
    // fadeSeconds is how long it takes to go from the clip before it to this one.
    void play(const std::string& name, float speed = 1, float fadeSeconds = 0.3f);

    // The rest is filled in by play() and animate().
    const Clip* clip = nullptr;
    float speed = 1;
    float fadeSeconds = 0;
    float time = 0;      // where we are in the clip, in seconds
    float sincePose = 0; // seconds since the pose last changed
    float sincePlay = 0; // seconds since the clip started
    Pose pose;           // the pose on the screen
    Pose fadeFrom;       // the pose on the screen when the clip started
    std::vector<glm::mat4> matrices; // the same pose, ready for the graphics card
};

// A system: moves every Animator forward in time.
void animate(entt::registry& registry, float seconds);
