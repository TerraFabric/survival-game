#define CGLTF_IMPLEMENTATION // the library is a single header. This puts its code in this file
#define _CRT_SECURE_NO_WARNINGS
#include "gltf.h"
#include "engine/files.h"
#include <glm/gtc/type_ptr.hpp>
#include <memory>
#include <stdexcept>

GltfFile::GltfFile(const std::string& path) : bytes(readFile(path)) {
    cgltf_options options{};
    cgltf_data* loaded = nullptr;
    cgltf_result result = cgltf_parse(&options, bytes.data(), bytes.size(), &loaded);
    std::unique_ptr<cgltf_data, decltype(&cgltf_free)> file(loaded, cgltf_free); // freed after an error
    if (result == cgltf_result_success) result = cgltf_load_buffers(&options, loaded, path.c_str());
    if (result == cgltf_result_success) result = cgltf_validate(loaded);
    if (result != cgltf_result_success) throw std::runtime_error("Could not load " + path);
    data = file.release();
}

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

std::vector<size_t> GltfFile::corners(const cgltf_primitive& part) {
    const size_t count = part.indices ? part.indices->count : findValues(part, cgltf_attribute_type_position)->count;
    std::vector<size_t> result(count);
    for (size_t i = 0; i < count; ++i) result[i] = part.indices ? cgltf_accessor_read_index(part.indices, i) : i;
    return result;
}

GltfFile::Material GltfFile::material(const cgltf_primitive& part) {
    Material result;
    if (!part.material || !part.material->has_pbr_metallic_roughness) return result;
    const cgltf_pbr_metallic_roughness& look = part.material->pbr_metallic_roughness;
    // The file stores this color as an amount of light. Images and our own colors are stored as the eye sees them.
    result.color = glm::pow(glm::make_vec3(look.base_color_factor), glm::vec3(1 / 2.2f));

    const cgltf_image* image = look.base_color_texture.texture ? look.base_color_texture.texture->image : nullptr;
    if (!image) return result;
    std::shared_ptr<const Texture>& texture = textures[image];
    if (!texture) {
        const std::string name = image->name ? image->name : "without a name";
        if (!image->buffer_view || !image->mime_type || std::string(image->mime_type) != "image/png")
            throw std::runtime_error("The image " + name + " has to be a PNG inside the .glb file");
        texture = std::make_shared<Texture>(Image(cgltf_buffer_view_data(image->buffer_view), image->buffer_view->size), true);
    }
    result.texture = texture;
    return result;
}
