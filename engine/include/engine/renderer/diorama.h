#pragma once
#include "engine/renderer/mesh.h"
#include "engine/renderer/texture.h"
#include <glm/glm.hpp>
#include <memory>

class Shader; // private to the engine

// Looks at a small world with perspective: things far away are smaller. As in Camera, x is right, y is up and z is towards us while yaw is 0.
struct DioramaView {
    glm::vec3 target{0};         // always in the middle of the picture
    float yaw = 0;
    float pitch = glm::radians(50.0f); // 90 degrees looks straight down. Not less than 25, or the top of the picture sees past the horizon
    float unitsPerPixel = 1;     // at the target
    glm::ivec2 size{1};          // of the picture, in pixels

    glm::vec3 groundAt(glm::vec2 pixel) const;   // the place on the ground that is drawn at this pixel, from the top left one
    glm::vec2 pixelOf(glm::vec3 position) const; // the other way around
    glm::mat4 matrix() const;                    // for places counted from the target
};

// Draws 3D shapes into a picture for the interface, such as a map with houses on it. It has nothing to do with the world that Renderer draws.
class Diorama {
public:
    Diorama();
    ~Diorama();
    Diorama(const Diorama&) = delete;
    Diorama& operator=(const Diorama&) = delete;

    void begin(const DioramaView& view, glm::vec3 background); // makes it empty
    void draw(const Mesh& mesh, glm::vec3 position, const Texture* texture = nullptr); // the same texture for the whole mesh. It doesn't repeat. A triangle is only seen from its front
    const Texture& end(); // for Ui::picture

private:
    DioramaView view;
    std::unique_ptr<Shader> shader;
    std::unique_ptr<Texture> picture, white;
    unsigned int depth = 0, framebuffer = 0;
    unsigned int smooth = 0; // how it reads a texture
};
