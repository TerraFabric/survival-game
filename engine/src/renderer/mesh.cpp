#include "engine/renderer/mesh.h"
#include <glad/glad.h>

Mesh::Mesh(const std::vector<Vertex>& vertices) : vertexCount(int(vertices.size())) {
    glCreateBuffers(1, &buffer);
    glNamedBufferStorage(buffer, vertices.size() * sizeof(Vertex), vertices.data(), 0);

    // Position, normal and color sit one after another, 3 floats each.
    glCreateVertexArrays(1, &vertexArray);
    glVertexArrayVertexBuffer(vertexArray, 0, buffer, 0, sizeof(Vertex));
    for (GLuint i = 0; i < 3; ++i) {
        glEnableVertexArrayAttrib(vertexArray, i);
        glVertexArrayAttribFormat(vertexArray, i, 3, GL_FLOAT, GL_FALSE, i * sizeof(glm::vec3));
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
