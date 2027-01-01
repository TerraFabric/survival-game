#include "vox/rendering/MeshBuilder.h"

#include <utility>

namespace vox
{
    void MeshBuilder::Add(const MeshData& piece, const PiecePlace& place)
    {
        for (const Surface& surface : piece.surfaces)
        {
            std::vector<Vertex>& group = m_Groups[surface.texture];
            for (int i = surface.firstVertex; i < surface.firstVertex + surface.vertexCount; ++i)
            {
                Vertex vertex = piece.vertices[i];
                vertex.position = vertex.position * place.stretch + place.position;
                vertex.normal = glm::normalize(vertex.normal / place.stretch);
                vertex.uv *= place.uvStretch;
                group.push_back(vertex);
            }
        }
    }

    std::shared_ptr<const Mesh> MeshBuilder::Build() const
    {
        std::vector<Vertex> vertices;
        std::vector<Surface> surfaces;
        for (const auto& [texture, group] : m_Groups)
        {
            surfaces.push_back({texture, static_cast<int>(vertices.size()), static_cast<int>(group.size())});
            vertices.insert(vertices.end(), group.begin(), group.end());
        }
        return std::make_shared<Mesh>(vertices, std::move(surfaces));
    }
}
