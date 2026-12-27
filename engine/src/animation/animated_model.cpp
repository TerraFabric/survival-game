#include "engine/animation/animated_model.h"
#include "engine/files.h"
#include "engine/renderer/image.h"
#include <algorithm>
#include <cstddef>
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <memory>
#include <stdexcept>
#include <unordered_map>
#define CGLTF_IMPLEMENTATION // the library is a single header. This puts its code in this file
#define _CRT_SECURE_NO_WARNINGS
#include <cgltf.h>

// One corner of a triangle. It follows up to 4 bones, and the weights say how much it follows each.
struct SkinnedVertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec3 color;
    glm::uvec4 bones;
    glm::vec4 weights; // together they are 1
};

// --- Reading the file

using BoneNumbers = std::unordered_map<const cgltf_node*, int>;

static BonePose readPose(const cgltf_node& node) {
    BonePose pose;
    if (node.has_translation) pose.position = glm::make_vec3(node.translation);
    if (node.has_rotation) pose.rotation = glm::quat(node.rotation[3], node.rotation[0], node.rotation[1], node.rotation[2]);
    if (node.has_scale) pose.scale = glm::make_vec3(node.scale);
    return pose;
}

// Adds a bone, then everything that hangs on it.
static void addBones(AnimatedModel& model, BoneNumbers& numbers, const cgltf_node& node, int parent) {
    int number = int(model.bones.size());
    numbers[&node] = number;
    model.bones.push_back({parent});
    model.restPose.push_back(readPose(node));
    for (size_t i = 0; i < node.children_count; ++i) addBones(model, numbers, *node.children[i], number);
}

static glm::vec4 readValue(const cgltf_accessor* accessor, size_t i) {
    glm::vec4 value(0);
    cgltf_accessor_read_float(accessor, i, &value.x, cgltf_num_components(accessor->type));
    return value;
}

static const cgltf_accessor* find(const cgltf_primitive& part, cgltf_attribute_type type) {
    const cgltf_accessor* accessor = cgltf_find_accessor(&part, type, 0);
    if (!accessor) throw std::runtime_error("The model misses normals, image coordinates or bone weights");
    return accessor;
}

static void addTriangles(std::vector<SkinnedVertex>& vertices, const cgltf_primitive& part, const cgltf_skin& skin,
                         const BoneNumbers& numbers, const Image& image) {
    const cgltf_accessor* positions = find(part, cgltf_attribute_type_position);
    const cgltf_accessor* normals = find(part, cgltf_attribute_type_normal);
    const cgltf_accessor* uvs = find(part, cgltf_attribute_type_texcoord);
    const cgltf_accessor* joints = find(part, cgltf_attribute_type_joints);
    const cgltf_accessor* weights = find(part, cgltf_attribute_type_weights);

    size_t count = part.indices ? part.indices->count : positions->count;
    for (size_t start = 0; start + 3 <= count; start += 3) {
        size_t corners[3];
        glm::vec2 middle(0);
        for (size_t i = 0; i < 3; ++i) {
            corners[i] = part.indices ? cgltf_accessor_read_index(part.indices, start + i) : start + i;
            middle += glm::vec2(readValue(uvs, corners[i])) / 3.0f;
        }
        // One color for the whole triangle, from the middle of its place in the image.
        glm::ivec2 pixel = glm::clamp(glm::ivec2(middle * glm::vec2(image.width, image.height)), glm::ivec2(0),
                                      glm::ivec2(image.width, image.height) - 1);
        glm::vec3 color = image.color(pixel.x, pixel.y);

        for (size_t corner : corners) {
            SkinnedVertex vertex{glm::vec3(readValue(positions, corner)), glm::vec3(readValue(normals, corner)), color,
                                 glm::uvec4(0), readValue(weights, corner)};
            glm::uvec4 joint(0);
            cgltf_accessor_read_uint(joints, corner, &joint.x, 4);
            for (int i = 0; i < 4; ++i) vertex.bones[i] = numbers.at(skin.joints[joint[i]]);
            vertices.push_back(vertex);
        }
    }
}

static Clip readClip(const cgltf_animation& animation, const BoneNumbers& numbers) {
    Clip clip;
    clip.name = animation.name ? animation.name : "";
    clip.name = clip.name.substr(clip.name.rfind('|') + 1); // "CharacterArmature|Walk" becomes "Walk"

    for (size_t i = 0; i < animation.channels_count; ++i) {
        const cgltf_animation_channel& channel = animation.channels[i];
        const cgltf_animation_sampler& sampler = *channel.sampler;
        if (!channel.target_node) continue;
        if (sampler.interpolation != cgltf_interpolation_type_linear)
            throw std::runtime_error("Clip " + clip.name + " uses keyframes that are not linear");

        // A channel is one kind of value of one bone. Put them together per bone.
        int bone = numbers.at(channel.target_node);
        auto track = std::find_if(clip.tracks.begin(), clip.tracks.end(), [&](const Track& t) { return t.bone == bone; });
        if (track == clip.tracks.end()) track = clip.tracks.insert(track, Track{bone});

        for (size_t key = 0; key < sampler.input->count; ++key) {
            float time = readValue(sampler.input, key).x;
            glm::vec4 value = readValue(sampler.output, key);
            clip.length = std::max(clip.length, time);
            if (channel.target_path == cgltf_animation_path_type_translation) {
                track->position.times.push_back(time);
                track->position.values.push_back(glm::vec3(value));
            } else if (channel.target_path == cgltf_animation_path_type_rotation) {
                track->rotation.times.push_back(time);
                track->rotation.values.push_back(glm::quat(value.w, value.x, value.y, value.z));
            } else if (channel.target_path == cgltf_animation_path_type_scale) {
                track->scale.times.push_back(time);
                track->scale.values.push_back(glm::vec3(value));
            }
        }
    }
    return clip;
}

AnimatedModel::AnimatedModel(const std::string& path, float scale) : scale(scale) {
    std::string bytes = readFile(path);
    cgltf_options options{};
    cgltf_data* loaded = nullptr;
    cgltf_result result = cgltf_parse(&options, bytes.data(), bytes.size(), &loaded);
    std::unique_ptr<cgltf_data, decltype(&cgltf_free)> file(loaded, cgltf_free); // freed at the end, also after an error
    if (result == cgltf_result_success) result = cgltf_load_buffers(&options, loaded, path.c_str());
    if (result == cgltf_result_success) result = cgltf_validate(loaded);
    if (result != cgltf_result_success) throw std::runtime_error("Could not load " + path);
    if (file->skins_count != 1 || file->images_count != 1 || !file->images[0].buffer_view)
        throw std::runtime_error(path + " should have one skeleton and one image inside it");

    BoneNumbers numbers;
    for (size_t i = 0; i < file->nodes_count; ++i)
        if (!file->nodes[i].parent) addBones(*this, numbers, file->nodes[i], -1);

    const cgltf_skin& skin = file->skins[0];
    for (size_t i = 0; i < skin.joints_count; ++i)
        cgltf_accessor_read_float(skin.inverse_bind_matrices, i, glm::value_ptr(bones[numbers.at(skin.joints[i])].toBone), 16);

    const cgltf_buffer_view& png = *file->images[0].buffer_view;
    Image image(cgltf_buffer_view_data(&png), png.size);
    std::vector<SkinnedVertex> vertices;
    for (size_t i = 0; i < file->nodes_count; ++i) {
        const cgltf_node& node = file->nodes[i];
        if (!node.mesh || !node.skin) continue; // things that don't bend, such as a knife in the hand, are left out
        for (size_t j = 0; j < node.mesh->primitives_count; ++j)
            addTriangles(vertices, node.mesh->primitives[j], skin, numbers, image);
    }

    for (size_t i = 0; i < file->animations_count; ++i) clips.push_back(readClip(file->animations[i], numbers));

    vertexCount = int(vertices.size());
    glCreateBuffers(1, &buffer);
    glNamedBufferStorage(buffer, vertices.size() * sizeof(SkinnedVertex), vertices.data(), 0);
    glCreateVertexArrays(1, &vertexArray);
    glVertexArrayVertexBuffer(vertexArray, 0, buffer, 0, sizeof(SkinnedVertex));
    glVertexArrayAttribFormat(vertexArray, 0, 3, GL_FLOAT, GL_FALSE, offsetof(SkinnedVertex, position));
    glVertexArrayAttribFormat(vertexArray, 1, 3, GL_FLOAT, GL_FALSE, offsetof(SkinnedVertex, normal));
    glVertexArrayAttribFormat(vertexArray, 2, 3, GL_FLOAT, GL_FALSE, offsetof(SkinnedVertex, color));
    glVertexArrayAttribIFormat(vertexArray, 3, 4, GL_UNSIGNED_INT, offsetof(SkinnedVertex, bones)); // I: stays an integer
    glVertexArrayAttribFormat(vertexArray, 4, 4, GL_FLOAT, GL_FALSE, offsetof(SkinnedVertex, weights));
    for (GLuint i = 0; i < 5; ++i) {
        glEnableVertexArrayAttrib(vertexArray, i);
        glVertexArrayAttribBinding(vertexArray, i, 0);
    }
}

AnimatedModel::~AnimatedModel() {
    glDeleteVertexArrays(1, &vertexArray);
    glDeleteBuffers(1, &buffer);
}

// --- Playing it

const Clip& AnimatedModel::clip(const std::string& name) const {
    for (const Clip& clip : clips)
        if (clip.name == name) return clip;
    throw std::runtime_error("The model has no clip called " + name);
}

static glm::vec3 between(glm::vec3 a, glm::vec3 b, float amount) { return glm::mix(a, b, amount); }
static glm::quat between(glm::quat a, glm::quat b, float amount) { return glm::slerp(a, b, amount); }

// The value at a moment: find the keyframes before and after it, and go from one to the other.
template <typename Value>
static void sampleKeys(const Keyframes<Value>& keys, float time, Value& value) {
    if (keys.times.empty()) return; // this bone keeps its rest value
    size_t after = std::upper_bound(keys.times.begin(), keys.times.end(), time) - keys.times.begin();
    if (after == 0) {
        value = keys.values.front();
    } else if (after == keys.times.size()) {
        value = keys.values.back();
    } else {
        float from = keys.times[after - 1], to = keys.times[after];
        value = between(keys.values[after - 1], keys.values[after], (time - from) / (to - from));
    }
}

Pose AnimatedModel::sample(const Clip& clip, float time) const {
    Pose pose = restPose;
    for (const Track& track : clip.tracks) {
        sampleKeys(track.position, time, pose[track.bone].position);
        sampleKeys(track.rotation, time, pose[track.bone].rotation);
        sampleKeys(track.scale, time, pose[track.bone].scale);
    }
    return pose;
}

std::vector<glm::mat4> AnimatedModel::matrices(const Pose& pose) const {
    std::vector<glm::mat4> result(bones.size());
    // First, where every bone is in the model. A bone moves along with its parent, which is already done.
    for (size_t i = 0; i < bones.size(); ++i) {
        glm::mat4 parent = bones[i].parent >= 0 ? result[bones[i].parent] : glm::scale(glm::mat4(1), glm::vec3(scale));
        result[i] = parent * glm::translate(glm::mat4(1), pose[i].position) * glm::mat4_cast(pose[i].rotation) *
                    glm::scale(glm::mat4(1), pose[i].scale);
    }
    // Then, a vertex goes into the bone's own space, and from there to where the bone is now.
    for (size_t i = 0; i < bones.size(); ++i) result[i] = result[i] * bones[i].toBone;
    return result;
}
