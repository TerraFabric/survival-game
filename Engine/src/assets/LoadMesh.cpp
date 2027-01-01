#include "vox/assets/LoadMesh.h"
#include "vox/assets/LoadTexture.h"

#define _CRT_SECURE_NO_WARNINGS
#define CGLTF_IMPLEMENTATION // the library is a single header. This puts its code in this file
#include <cgltf.h>

#include <glm/gtc/type_ptr.hpp>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>

namespace vox
{
    using File = std::unique_ptr<cgltf_data, decltype(&cgltf_free)>; // frees itself, also after an error

    static File Open(const std::string& path)
    {
        cgltf_options options{};
        cgltf_data* data = nullptr;
        if (cgltf_parse_file(&options, path.c_str(), &data) != cgltf_result_success)
            throw std::runtime_error("Failed to open model: " + path);

        File file(data, cgltf_free);
        if (cgltf_load_buffers(&options, data, path.c_str()) != cgltf_result_success || cgltf_validate(data) != cgltf_result_success)
            throw std::runtime_error("The model is damaged: " + path);
        return file;
    }

    // The value of one corner in a list, such as its position.
    static glm::vec3 Read(const cgltf_accessor* list, cgltf_size corner)
    {
        glm::vec4 value(0); // colors can have 4 numbers
        cgltf_accessor_read_float(list, corner, glm::value_ptr(value), 4);
        return glm::vec3(value);
    }

    static glm::vec3 GetColor(const cgltf_material* material)
    {
        if (!material || !material->has_pbr_metallic_roughness) return glm::vec3(1);
        return glm::make_vec3(material->pbr_metallic_roughness.base_color_factor);
    }

    // The image that gives a material its color. Null if it has none.
    static const cgltf_texture_view* GetImage(const cgltf_material* material)
    {
        if (!material || !material->has_pbr_metallic_roughness) return nullptr;
        const cgltf_texture_view& view = material->pbr_metallic_roughness.base_color_texture;
        return view.texture && view.texture->image ? &view : nullptr;
    }

    static std::shared_ptr<Texture> ReadImage(const cgltf_image& image, const std::string& path)
    {
        if (!image.buffer_view) throw std::runtime_error("Export the model as .glb, so its images are inside: " + path);
        return ReadTexture(cgltf_buffer_view_data(image.buffer_view), image.buffer_view->size, path);
    }

    // A part is all triangles of an object that have the same material.
    static void AddPart(std::vector<Vertex>& vertices, const cgltf_primitive& part, const glm::mat4& transform)
    {
        const cgltf_accessor* positions = cgltf_find_accessor(&part, cgltf_attribute_type_position, 0);
        const cgltf_accessor* normals = cgltf_find_accessor(&part, cgltf_attribute_type_normal, 0);
        const cgltf_accessor* colors = cgltf_find_accessor(&part, cgltf_attribute_type_color, 0);
        const cgltf_texture_view* image = GetImage(part.material);
        const cgltf_accessor* uvs = image ? cgltf_find_accessor(&part, cgltf_attribute_type_texcoord, image->texcoord) : nullptr;
        if (part.type != cgltf_primitive_type_triangles || !positions) return; // such as loose lines and points
        if (part.has_draco_mesh_compression) throw std::runtime_error("Export the model without compression");

        const glm::mat3 normalTransform = glm::transpose(glm::inverse(glm::mat3(transform))); // right also for a stretched object
        const glm::vec3 materialColor = GetColor(part.material);

        // Corners that triangles share are only once in the file, and the indices say which ones make each triangle.
        const cgltf_size count = part.indices ? part.indices->count : positions->count;
        const size_t first = vertices.size();
        for (cgltf_size i = 0; i < count; ++i)
        {
            const cgltf_size corner = part.indices ? cgltf_accessor_read_index(part.indices, i) : i;

            Vertex vertex;
            vertex.position = glm::vec3(transform * glm::vec4(Read(positions, corner), 1));
            vertex.normal = normals ? glm::normalize(normalTransform * Read(normals, corner)) : glm::vec3(0);

            // The file stores colors as amounts of light, and we use them as the eye sees them.
            const glm::vec3 light = materialColor * (colors ? Read(colors, corner) : glm::vec3(1));
            vertex.color = glm::pow(light, glm::vec3(1 / 2.2f));
            if (uvs) vertex.uv = glm::vec2(Read(uvs, corner));
            vertices.push_back(vertex);
        }

        if (normals) return;
        for (size_t i = first; i + 2 < vertices.size(); i += 3) // each triangle faces where its corners say
        {
            const glm::vec3 a = vertices[i].position, b = vertices[i + 1].position, c = vertices[i + 2].position;
            const glm::vec3 normal = glm::normalize(glm::cross(b - a, c - a));
            for (size_t j = i; j < i + 3; ++j) vertices[j].normal = normal;
        }
    }

    using Groups = std::map<const cgltf_image*, std::vector<Vertex>>; // what shares an image is drawn together. Null: no image
    using Images = std::map<const cgltf_image*, std::shared_ptr<Texture>>;

    static void AddObject(Groups& groups, const cgltf_node& object)
    {
        glm::mat4 transform; // where it was put in Blender
        cgltf_node_transform_world(&object, glm::value_ptr(transform));
        for (cgltf_size i = 0; i < object.mesh->primitives_count; ++i)
        {
            const cgltf_primitive& part = object.mesh->primitives[i];
            const cgltf_texture_view* image = GetImage(part.material);
            AddPart(groups[image ? image->texture->image : nullptr], part, transform);
        }
    }

    // Puts the groups one after another into one shape. Pieces of a file share its images.
    static MeshData JoinGroups(const Groups& groups, Images& images, const std::string& path)
    {
        MeshData data;
        for (const auto& [image, group] : groups)
        {
            if (group.empty()) continue;
            std::shared_ptr<Texture>& texture = images[image];
            if (image && !texture) texture = ReadImage(*image, path);
            data.surfaces.push_back({texture, static_cast<int>(data.vertices.size()), static_cast<int>(group.size())});
            data.vertices.insert(data.vertices.end(), group.begin(), group.end());
        }
        return data;
    }

    std::shared_ptr<Mesh> LoadMesh(const std::string& path)
    {
        const File file = Open(path);

        Groups groups;
        for (cgltf_size i = 0; i < file->nodes_count; ++i)
            if (file->nodes[i].mesh) AddObject(groups, file->nodes[i]); // others are such as a camera or a lamp

        Images images;
        MeshData data = JoinGroups(groups, images, path);
        if (data.vertices.empty()) throw std::runtime_error("There is no shape in the model: " + path);
        return std::make_shared<Mesh>(data.vertices, std::move(data.surfaces));
    }

    std::shared_ptr<MeshDataPieces> LoadMeshDataPieces(const std::string& path)
    {
        const File file = Open(path);

        auto pieces = std::make_shared<MeshDataPieces>();
        Images images;
        for (cgltf_size i = 0; i < file->nodes_count; ++i)
        {
            const cgltf_node& object = file->nodes[i];
            if (!object.mesh || !object.name) continue;

            Groups groups;
            AddObject(groups, object);
            MeshData data = JoinGroups(groups, images, path);
            if (!data.vertices.empty()) pieces->emplace(object.name, std::move(data));
        }
        return pieces;
    }

    std::shared_ptr<MeshPieces> LoadMeshPieces(const std::string& path)
    {
        auto pieces = std::make_shared<MeshPieces>();
        for (auto& [name, data] : *LoadMeshDataPieces(path)) pieces->emplace(name, std::make_shared<Mesh>(data.vertices, std::move(data.surfaces)));
        return pieces;
    }
}
