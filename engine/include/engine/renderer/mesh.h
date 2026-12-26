#pragma once
#include <glm/glm.hpp>
#include <vector>

// One corner of a triangle.
struct Vertex {
    glm::vec3 position;
    glm::vec3 normal; // the direction the surface faces, for the light
    glm::vec3 color;
};

// Adds the 12 triangles of a box.
void addBox(std::vector<Vertex>& vertices, glm::vec3 center, glm::vec3 size, glm::vec3 color);

// A 3D shape in the graphics card's memory. Every 3 vertices make a triangle.
class Mesh {
public:
    explicit Mesh(const std::vector<Vertex>& vertices);
    ~Mesh();
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    unsigned int vertexArray = 0; // tells OpenGL how to read the buffer
    int vertexCount = 0;

private:
    unsigned int buffer = 0;
};
