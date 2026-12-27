#include "../gltf.h"
#include "engine/renderer/mesh.h"
#include <glm/gtc/type_ptr.hpp>

// How the leaves of a plant move: for each corner its sway and windPoint, see Vertex. Written by add_object in
// tools/blender/shapes.py. Null for everything that stands still.
static const cgltf_accessor* findWind(const cgltf_primitive& part) {
    for (size_t i = 0; i < part.attributes_count; ++i)
        if (part.attributes[i].name == std::string("_WIND")) return part.attributes[i].data;
    return nullptr;
}

std::unordered_map<std::string, LoadedShape> loadShapes(const std::string& path) {
    GltfFile file(path);
    std::unordered_map<std::string, LoadedShape> shapes;
    for (size_t i = 0; i < file->nodes_count; ++i) {
        const cgltf_node& node = file->nodes[i];
        if (!node.mesh || !node.name) continue;

        glm::mat4 place; // where the object was moved to in Blender
        cgltf_node_transform_world(&node, glm::value_ptr(place));
        const glm::mat3 turn = glm::transpose(glm::inverse(glm::mat3(place))); // keeps normals right, also if it was stretched

        auto& [vertices, surfaces] = shapes[node.name];
        for (size_t j = 0; j < node.mesh->primitives_count; ++j) {
            const cgltf_primitive& part = node.mesh->primitives[j];
            const cgltf_accessor* positions = findValues(part, cgltf_attribute_type_position);
            const cgltf_accessor* normals = findValues(part, cgltf_attribute_type_normal);
            const cgltf_accessor* winds = findWind(part);
            const cgltf_accessor* uvs = cgltf_find_accessor(&part, cgltf_attribute_type_texcoord, 0); // null if it needs none
            const GltfFile::Material material = file.material(part);
            const int first = int(vertices.size());
            for (size_t corner : GltfFile::corners(part)) {
                glm::vec4 wind = winds ? readValue(winds, corner) : glm::vec4(0);
                vertices.push_back({glm::vec3(place * glm::vec4(glm::vec3(readValue(positions, corner)), 1)),
                                    glm::normalize(turn * glm::vec3(readValue(normals, corner))), material.color, wind.x, {wind.y, wind.z},
                                    uvs ? glm::vec2(readValue(uvs, corner)) : glm::vec2(0)});
            }
            surfaces.push_back({material.texture, first, int(vertices.size()) - first});
        }
    }
    return shapes;
}
