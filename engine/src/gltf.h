#pragma once
#include "engine/renderer/image.h"
#include <cgltf.h>
#include <string>

// A glTF file (.glb), as AnimatedModel and loadShapes read it. All its colors come from one image inside it.
class GltfFile {
public:
    explicit GltfFile(const std::string& path); // throws if something is wrong with it
    ~GltfFile();
    GltfFile(const GltfFile&) = delete;
    GltfFile& operator=(const GltfFile&) = delete;

    // The numbers of the three corners of a triangle, and one color for all of it, from the middle of its place in the image.
    struct Triangle {
        size_t corners[3];
        glm::vec3 color;
    };
    std::vector<Triangle> triangles(const cgltf_primitive& part) const;

    const cgltf_data& operator*() const { return *data; }
    const cgltf_data* operator->() const { return data; }

private:
    std::string bytes; // data points into it
    cgltf_data* data = nullptr;
    Image image;
};

// One value of a list in the file, such as the position of a corner.
glm::vec4 readValue(const cgltf_accessor* list, size_t i);
// The list with the positions, normals and so on of a shape.
const cgltf_accessor* findValues(const cgltf_primitive& part, cgltf_attribute_type type);
