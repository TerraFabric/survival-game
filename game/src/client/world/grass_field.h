#pragma once
#include <engine/renderer/mesh.h>
#include <engine/renderer/renderer.h>
#include <engine/renderer/texture.h>
#include <entt/entt.hpp>
#include <memory>
#include <vector>

// The ground of the whole map, and the grass on it.
class GrassField {
public:
    GrassField();
    void grow(entt::registry& registry); // again, if the floors have changed. No grass grows below them
    void render(Renderer& renderer) const; // only the ground. The grass is an entity

private:
    Texture ground;
    entt::entity field = entt::null; // has the grass
    std::vector<glm::vec4> covered;  // where floors are, see makeGrass
    std::unique_ptr<Mesh> grass;     // made again when that changes
};
