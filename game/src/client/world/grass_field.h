#pragma once
#include "shared/ground.h"
#include <engine/renderer/camera.h>
#include <engine/renderer/mesh.h>
#include <engine/renderer/renderer.h>
#include <engine/renderer/texture.h>
#include <entt/entt.hpp>
#include <map>
#include <memory>
#include <utility>
#include <vector>

// The ground and the grass on it, in patches. Only the ones on the screen exist.
class GrassField {
public:
    // Every frame, after the camera has moved. A patch that comes into sight is made, and also one where the ground or the floors have changed: no grass grows below a floor.
    // That takes a moment, so it is only one each time, unless there is nothing to see yet.
    void grow(const entt::registry& registry, const Camera& camera, glm::vec3 target, glm::ivec2 windowSize);
    void render(Renderer& renderer) const;

private:
    struct Patch {
        std::unique_ptr<Texture> ground;
        std::unique_ptr<Mesh> grass;
        std::vector<GroundId> tiles;    // what it was made from
        std::vector<glm::vec4> lines;   // on the road
        std::vector<glm::vec4> covered; // where floors are, see makeGrass
    };
    std::map<std::pair<int, int>, Patch> patches; // by their place in x and z
};
