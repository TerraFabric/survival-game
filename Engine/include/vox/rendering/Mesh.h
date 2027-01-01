#pragma once

#include "vox/rendering/Texture.h"

#include <cstdint>
#include <glm/glm.hpp>
#include <memory>
#include <vector>

namespace vox
{
    struct Vertex
    {
        glm::vec3 position;
        glm::vec3 normal;
        glm::vec3 color;    // multiplied with the texture, if there is one
        glm::vec2 uv{0};    // its place in the texture: 0 to 1, from the top left
    };

    // Triangles that share a texture.
    struct Surface
    {
        std::shared_ptr<const Texture> texture; // null: only the colors of the vertices
        int firstVertex = 0;
        int vertexCount = 0;
    };

    class Mesh
    {
    public:
        Mesh(const std::vector<Vertex>& vertices); // without textures
        Mesh(const std::vector<Vertex>& vertices, std::vector<Surface> surfaces);
        ~Mesh();
        Mesh(const Mesh&) = delete;
        Mesh& operator=(const Mesh&) = delete;

        void Bind() const;
        int GetVertexCount() const { return m_VertexCount; }
        const std::vector<Surface>& GetSurfaces() const { return m_Surfaces; }

        // A ball around all of it, in its own space.
        glm::vec3 GetMiddle() const { return m_Middle; }
        float GetRadius() const { return m_Radius; }
        glm::vec3 GetSize() const { return m_Size; }

        // Never used again for another mesh, not even after this one is deleted.
        std::uint64_t GetNumber() const { return m_Number; }

    private:
        unsigned int m_VertexArray = 0;
        unsigned int m_Buffer = 0;
        int m_VertexCount = 0;
        glm::vec3 m_Middle{0};
        float m_Radius = 0;
        glm::vec3 m_Size{0};
        std::uint64_t m_Number = 0;
        std::vector<Surface> m_Surfaces;
    };
}
