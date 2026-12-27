#define CGLTF_IMPLEMENTATION // the library is a single header. This puts its code in this file
#define _CRT_SECURE_NO_WARNINGS
#include "gltf.h"
#include "engine/files.h"
#include <memory>
#include <stdexcept>

// Fills in data, and returns the image that is inside the file.
static Image open(const std::string& path, const std::string& bytes, cgltf_data*& data) {
    cgltf_options options{};
    cgltf_data* loaded = nullptr;
    cgltf_result result = cgltf_parse(&options, bytes.data(), bytes.size(), &loaded);
    std::unique_ptr<cgltf_data, decltype(&cgltf_free)> file(loaded, cgltf_free); // freed after an error
    if (result == cgltf_result_success) result = cgltf_load_buffers(&options, loaded, path.c_str());
    if (result == cgltf_result_success) result = cgltf_validate(loaded);
    if (result != cgltf_result_success) throw std::runtime_error("Could not load " + path);
    if (file->images_count != 1 || !file->images[0].buffer_view) throw std::runtime_error(path + " should have one image inside it");

    const cgltf_buffer_view& png = *file->images[0].buffer_view;
    Image image(cgltf_buffer_view_data(&png), png.size);
    data = file.release();
    return image;
}

GltfFile::GltfFile(const std::string& path) : bytes(readFile(path)), image(open(path, bytes, data)) {}

GltfFile::~GltfFile() { cgltf_free(data); }

glm::vec4 readValue(const cgltf_accessor* list, size_t i) {
    glm::vec4 value(0);
    cgltf_accessor_read_float(list, i, &value.x, cgltf_num_components(list->type));
    return value;
}

const cgltf_accessor* findValues(const cgltf_primitive& part, cgltf_attribute_type type) {
    const cgltf_accessor* list = cgltf_find_accessor(&part, type, 0);
    if (!list) throw std::runtime_error("The model misses normals, image coordinates or bone weights");
    return list;
}

std::vector<GltfFile::Triangle> GltfFile::triangles(const cgltf_primitive& part) const {
    const cgltf_accessor* uvs = findValues(part, cgltf_attribute_type_texcoord);
    const size_t count = part.indices ? part.indices->count : uvs->count;
    std::vector<Triangle> result;
    for (size_t start = 0; start + 3 <= count; start += 3) {
        Triangle triangle{};
        glm::vec2 middle(0);
        for (size_t i = 0; i < 3; ++i) {
            triangle.corners[i] = part.indices ? cgltf_accessor_read_index(part.indices, start + i) : start + i;
            middle += glm::vec2(readValue(uvs, triangle.corners[i])) / 3.0f;
        }
        glm::ivec2 size(image.width, image.height);
        glm::ivec2 pixel = glm::clamp(glm::ivec2(middle * glm::vec2(size)), glm::ivec2(0), size - 1);
        triangle.color = image.color(pixel.x, pixel.y);
        result.push_back(triangle);
    }
    return result;
}
