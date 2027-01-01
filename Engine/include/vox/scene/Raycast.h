#pragma once

#include "vox/core/ClientOnly.h"

#include "vox/scene/Scene.h"

#include <functional>
#include <glm/glm.hpp>

namespace vox
{
    // Data of the scene: the line into the world that is under the mouse, in the picture that is on the screen now.
    struct MouseRay
    {
        glm::vec3 origin{0};
        glm::vec3 direction{0, -1, 0}; // length 1
    };

    // The closest thing on the line, from all entities with a mesh for which "counts" says yes. Not valid if there is none.
    // It looks at the box around each mesh, not at its triangles.
    Entity Raycast(Scene& scene, const MouseRay& ray, const std::function<bool(Entity)>& counts);
}