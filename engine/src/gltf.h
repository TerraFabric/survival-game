#pragma once
#include "engine/renderer/texture.h"
#include <cgltf.h>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

// A glTF file (.glb), as AnimatedModel and loadShapes read it. Its images have to be inside it, as PNG.
class GltfFile {
public:
    explicit GltfFile(const std::string& path); // throws if something is wrong with it
    ~GltfFile();
    GltfFile(const GltfFile&) = delete;
    GltfFile& operator=(const GltfFile&) = delete;

    // The number of each corner in the lists below. Every 3 make a triangle.
    static std::vector<size_t> corners(const cgltf_primitive& part);

    struct Material {
        glm::vec3 color{1}; // multiplied with the texture
        std::shared_ptr<const Texture> texture; // null if it only has a color
    };
    Material material(const cgltf_primitive& part);

    const cgltf_data& operator*() const { return *data; }
    const cgltf_data* operator->() const { return data; }

private:
    std::string bytes; // data points into it
    cgltf_data* data = nullptr;
    std::unordered_map<const cgltf_image*, std::shared_ptr<const Texture>> textures; // shapes can share them
};

// One value of a list in the file, such as the position of a corner.
glm::vec4 readValue(const cgltf_accessor* list, size_t i);
// The list with the positions, normals and so on of a shape.
const cgltf_accessor* findValues(const cgltf_primitive& part, cgltf_attribute_type type);
