#include "vox/rendering/Mesh.h"

#include <glad/gl.h>
#include <algorithm>
#include <cstddef>
#include <utility>

namespace vox
{
    Mesh::Mesh(const std::vector<Vertex>& vertices)
        : Mesh(vertices, {{nullptr, 0, static_cast<int>(vertices.size())}})
    {
    }

    Mesh::Mesh(const std::vector<Vertex>& vertices, std::vector<Surface> surfaces)
        : m_VertexCount(static_cast<int>(vertices.size())), m_Surfaces(std::move(surfaces))
    {
        static std::uint64_t made = 0;
        m_Number = ++made;

        if (!vertices.empty())
        {
            glm::vec3 lowest = vertices[0].position, highest = lowest;
            for (const Vertex& vertex : vertices)
            {
                lowest = glm::min(lowest, vertex.position);
                highest = glm::max(highest, vertex.position);
            }
            m_Middle = (lowest + highest) / 2.0f;
            m_Size = highest - lowest;
            for (const Vertex& vertex : vertices)
                m_Radius = std::max(m_Radius, glm::distance(vertex.position, m_Middle));
        }

        glCreateBuffers(1, &m_Buffer);
        glNamedBufferData(m_Buffer, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

        glCreateVertexArrays(1, &m_VertexArray);
        glVertexArrayVertexBuffer(m_VertexArray, 0, m_Buffer, 0, sizeof(Vertex));

        // Where each part of a Vertex starts. Its place in this list is its "location" in the vertex shader.
        const std::size_t offsets[] = {offsetof(Vertex, position), offsetof(Vertex, normal), offsetof(Vertex, color), offsetof(Vertex, uv)};
        const GLint sizes[] = {3, 3, 3, 2}; // how many numbers each has
        for (GLuint location = 0; location < 4; ++location)
        {
            glEnableVertexArrayAttrib(m_VertexArray, location);
            glVertexArrayAttribFormat(m_VertexArray, location, sizes[location], GL_FLOAT, GL_FALSE, static_cast<GLuint>(offsets[location]));
            glVertexArrayAttribBinding(m_VertexArray, location, 0);
        }
    }

    Mesh::~Mesh()
    {
        glDeleteVertexArrays(1, &m_VertexArray);
        glDeleteBuffers(1, &m_Buffer);
    }

    void Mesh::Bind() const
    {
        glBindVertexArray(m_VertexArray);
    }
}
