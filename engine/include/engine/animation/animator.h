#pragma once
#include "engine/animation/animated_model.h"
#include "engine/scene/components.h"
#include <entt/entt.hpp>
#include <optional>

// A component that draws an AnimatedModel and plays its clips.
struct Animator {
    const AnimatedModel* model; // owned by the scene
    float posesPerSecond = 0;   // 0 is a new pose in every frame. 10 looks like hand-drawn pixel art, but then the feet slide over the ground
    bool hidden = false;        // not drawn at all, also what is attached to it
    bool silhouette = false;    // shows the parts behind other things as a flat color
    std::vector<const ModelPart*> parts{}; // what to draw, such as the body and a jacket. Empty is the whole model

    std::optional<Transform> drawnAt{}; // somewhere else than at its own Transform, such as on a bed that he stands next to

    // Call it as often as you like: a clip that is already playing just goes on.
    // fadeSeconds is how long it takes to go from the clip before it to this one.
    void play(const std::string& name, float speed = 1, float fadeSeconds = 0.3f);

    // Plays a second clip on one bone and all that hangs on it, while the rest of the body goes on with the first:
    // such as an arm that carries something while he walks. An empty name goes back to only the first clip.
    void playOnTop(const std::string& name, const std::string& bone);

    // The rest is filled in by play(), playOnTop() and animate().
    const Clip* clip = nullptr;
    float speed = 1;
    float fadeSeconds = 0;
    float time = 0;      // where we are in the clip, in seconds
    float sincePose = 0; // seconds since the pose last changed
    float sincePlay = 0; // seconds since the clip started
    Pose pose;           // without what playOnTop() adds
    Pose fadeFrom;       // the pose when the clip started
    const Clip* topClip = nullptr;
    std::vector<bool> topBones; // for each bone: does topClip move it?
    float topTime = 0;
    float topAmount = 0;    // 0 is only the first clip, 1 only topClip. In between while it starts or ends
    bool topWanted = false; // or it is ending
    std::vector<glm::mat4> matrices; // the same pose, ready for the graphics card
};

// On something with a Model but without a Transform: it moves along with a bone, like a tool in a hand.
struct Attached {
    entt::entity to; // has an Animator
    int bone;
    glm::mat4 place; // from the shape's own space to the character's, in the pose the character was modeled in
};

// Where a point of something Attached is in the world, such as the end of a torch in a hand.
glm::vec3 pointOf(const entt::registry& registry, const Attached& attached, glm::vec3 point);

// A system: moves every Animator forward in time.
void animate(entt::registry& registry, float seconds);
