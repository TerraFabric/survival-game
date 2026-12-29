#include "engine/renderer/mesh.h"
#include <glad/glad.h>

Mesh::Mesh(const LoadedShape& shape) : Mesh(shape.vertices) { surfaces = shape.surfaces; }

Mesh::Mesh(const std::vector<Vertex>& vertices) : surfaces{{nullptr, 0, int(vertices.size())}} {
    glCreateBuffers(1, &buffer);
    glNamedBufferStorage(buffer, vertices.size() * sizeof(Vertex), vertices.data(), 0);

    if (!vertices.empty()) low = high = vertices[0].position;
    for (const Vertex& vertex : vertices) {
        low = glm::min(low, vertex.position);
        high = glm::max(high, vertex.position);
        radius = glm::max(radius, glm::length(vertex.position));
    }

    // How many floats each part of a Vertex has. They sit one after another in memory.
    const GLint sizes[] = {3, 3, 3, 1, 2, 2}; // position, normal, color, sway, windPoint, uv
    GLuint offset = 0;
    glCreateVertexArrays(1, &vertexArray);
    glVertexArrayVertexBuffer(vertexArray, 0, buffer, 0, sizeof(Vertex));
    for (GLuint i = 0; i < 6; ++i) {
        glEnableVertexArrayAttrib(vertexArray, i);
        glVertexArrayAttribFormat(vertexArray, i, sizes[i], GL_FLOAT, GL_FALSE, offset);
        offset += sizes[i] * sizeof(float);
        glVertexArrayAttribBinding(vertexArray, i, 0);
    }
}

Mesh::~Mesh() {
    glDeleteVertexArrays(1, &vertexArray);
    glDeleteBuffers(1, &buffer);
}

void addBox(std::vector<Vertex>& vertices, glm::vec3 center, glm::vec3 size, glm::vec3 color) {
    const glm::vec3 normals[] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    for (glm::vec3 normal : normals) {
        // Two directions along this side of the box.
        glm::vec3 a(normal.y, normal.z, normal.x);
        glm::vec3 b = glm::cross(normal, a);
        const glm::vec3 corners[] = {normal - a - b, normal + a - b, normal + a + b, normal - a + b};
        for (int i : {0, 1, 2, 0, 2, 3})
            vertices.push_back({center + corners[i] * size * 0.5f, normal, color});
    }
}
