#pragma once
#include "engine/renderer/mesh.h"
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <string>
#include <vector>

// Where a bone is, compared to its parent bone.
struct BonePose {
    glm::vec3 position{0};
    glm::quat rotation{1, 0, 0, 0}; // a quaternion: one rotation around any axis, easy to blend
    glm::vec3 scale{1};
};
using Pose = std::vector<BonePose>; // one for each bone

struct Bone {
    std::string name;
    int parent;           // the bone it hangs on, or -1. Parents always come before their children
    glm::mat4 toBone{1};  // from the model's space to the bone's own space, in the pose it was modeled in
};

// A value at a few moments. sample() in animated_model.cpp fills in the time between them.
template <typename Value>
struct Keyframes {
    std::vector<float> times; // in seconds
    std::vector<Value> values;
};

// The keyframes of one bone. Empty ones mean that it stays as in the rest pose.
struct Track {
    int bone;
    Keyframes<glm::vec3> position;
    Keyframes<glm::quat> rotation;
    Keyframes<glm::vec3> scale;
};

// One animation, such as Walk.
struct Clip {
    std::string name;
    float length = 0; // in seconds
    std::vector<Track> tracks;
};

// Some of the triangles of a model, such as the body or a jacket.
struct ModelPart {
    std::string name; // of the object in the file
    std::vector<Surface> surfaces;
};

// A part as someone shows it now: in another color, or with stains on it.
struct ShownPart {
    const ModelPart* part;
    glm::vec3 tint{1};         // its own colors are multiplied with it
    float dirt = 0, blood = 0; // how much is covered, from 0 to 1. The spots stay at the same places
};

// A shape with a skeleton and its animations, from a glTF file (.glb).
class AnimatedModel {
public:
    AnimatedModel(const std::string& path, float scale); // everything has to be in one .glb file
    ~AnimatedModel();
    AnimatedModel(const AnimatedModel&) = delete;
    AnimatedModel& operator=(const AnimatedModel&) = delete;

    const Clip& clip(const std::string& name) const;
    const ModelPart* part(const std::string& name) const; // null if it has none with this name
    int bone(const std::string& name) const;
    glm::mat4 boneSpace(int bone) const; // from the bone's own space to the model's, in the pose it was modeled in
    Pose sample(const Clip& clip, float time) const;       // the pose at that moment of the clip
    std::vector<glm::mat4> matrices(const Pose& pose) const; // how each bone moves the vertices attached to it

    std::vector<Bone> bones;
    Pose restPose;
    std::vector<Clip> clips;
    std::vector<ModelPart> parts; // together they are the whole model
    float scale;

    unsigned int vertexArray = 0;

private:
    unsigned int buffer = 0;
};
