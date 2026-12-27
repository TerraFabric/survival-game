#include "../gltf.h"
#include "engine/renderer/mesh.h"
#include <glm/gtc/type_ptr.hpp>

std::unordered_map<std::string, std::vector<Vertex>> loadShapes(const std::string& path) {
    GltfFile file(path);
    std::unordered_map<std::string, std::vector<Vertex>> shapes;
    for (size_t i = 0; i < file->nodes_count; ++i) {
        const cgltf_node& node = file->nodes[i];
        if (!node.mesh || !node.name) continue;

        glm::mat4 place; // where the object was moved to in Blender
        cgltf_node_transform_world(&node, glm::value_ptr(place));
        const glm::mat3 turn = glm::transpose(glm::inverse(glm::mat3(place))); // keeps normals right, also if it was stretched

        std::vector<Vertex>& vertices = shapes[node.name];
        for (size_t j = 0; j < node.mesh->primitives_count; ++j) {
            const cgltf_primitive& part = node.mesh->primitives[j];
            const cgltf_accessor* positions = findValues(part, cgltf_attribute_type_position);
            const cgltf_accessor* normals = findValues(part, cgltf_attribute_type_normal);
            for (const GltfFile::Triangle& triangle : file.triangles(part))
                for (size_t corner : triangle.corners)
                    vertices.push_back({glm::vec3(place * glm::vec4(glm::vec3(readValue(positions, corner)), 1)),
                                        glm::normalize(turn * glm::vec3(readValue(normals, corner))), triangle.color});
        }
    }
    return shapes;
}
