#pragma once
#include "engine/renderer/texture.h"
#include <glm/glm.hpp>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

// One corner of a triangle.
struct Vertex {
    glm::vec3 position;
    glm::vec3 normal; // the direction the surface faces, for the light
    glm::vec3 color;  // multiplied with the texture, if there is one
    float sway = 0;          // how many pixels the wind can push this corner
    glm::vec2 windPoint{0};  // the x and z where it feels the wind. Corners that share it move together
    glm::vec2 uv{0};         // its place in the texture: 0 to 1, from the top left. The texture repeats outside of that
};

// Triangles that share a texture.
struct Surface {
    std::shared_ptr<const Texture> texture; // null: only the colors of the corners
    int firstVertex = 0, vertexCount = 0;
};

// A shape from a file, before it goes to the graphics card. Its surfaces together are all of its vertices.
struct LoadedShape {
    std::vector<Vertex> vertices;
    std::vector<Surface> surfaces;
};

// Adds the 12 triangles of a box.
void addBox(std::vector<Vertex>& vertices, glm::vec3 center, glm::vec3 size, glm::vec3 color);

// All the shapes in a glTF file (.glb), by the names they have in there. They don't bend, see AnimatedModel for that.
std::unordered_map<std::string, LoadedShape> loadShapes(const std::string& path);

// A 3D shape in the graphics card's memory. Every 3 vertices make a triangle.
class Mesh {
public:
    explicit Mesh(const std::vector<Vertex>& vertices); // without textures
    explicit Mesh(const LoadedShape& shape);
    ~Mesh();
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    unsigned int vertexArray = 0; // tells OpenGL how to read the buffer
    std::vector<Surface> surfaces;
    glm::vec3 low{0}, high{0}; // the box around it: its smallest and its largest corner
    float radius = 0; // from its own middle, 0 0 0, to the furthest corner

private:
    unsigned int buffer = 0;
};
