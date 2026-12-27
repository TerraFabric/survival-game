#pragma once
#include <glm/glm.hpp>
#include <string>
#include <unordered_map>
#include <vector>

// One corner of a triangle.
struct Vertex {
    glm::vec3 position;
    glm::vec3 normal; // the direction the surface faces, for the light
    glm::vec3 color;
    float sway = 0;          // how many pixels the wind can push this corner
    glm::vec2 windPoint{0};  // the x and z where it feels the wind. Corners that share it move together
};

// Adds the 12 triangles of a box.
void addBox(std::vector<Vertex>& vertices, glm::vec3 center, glm::vec3 size, glm::vec3 color);

// All the shapes in a glTF file (.glb), by the names they have in there. They don't bend, see AnimatedModel for that.
std::unordered_map<std::string, std::vector<Vertex>> loadShapes(const std::string& path);

// A 3D shape in the graphics card's memory. Every 3 vertices make a triangle.
class Mesh {
public:
    explicit Mesh(const std::vector<Vertex>& vertices);
    ~Mesh();
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    unsigned int vertexArray = 0; // tells OpenGL how to read the buffer
    int vertexCount = 0;
    glm::vec3 low{0}, high{0}; // the box around it: its smallest and its largest corner

private:
    unsigned int buffer = 0;
};
