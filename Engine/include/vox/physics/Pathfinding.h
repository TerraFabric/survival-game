#pragma once

#include "vox/scene/Scene.h"

#include <functional>
#include <glm/glm.hpp>
#include <vector>

namespace vox
{
    struct PathRequest
    {
        glm::vec3 from{0};
        glm::vec3 to{0};
        float radius = 0.5f;
        float height = 2.0f;
        float stopDistance = 0.5f;     // close enough to the goal
        std::function<bool(Entity)> canPass = {}; // colliders that don't count, such as a door that he will open. Empty: all count
    };
    
    // The corners on the way around all colliders, with straight lines between them. The last one is close enough to the goal.
    // Empty if there is no way, or if it is too far to find one. The ground is flat: every corner is as high as "from".
    std::vector<glm::vec3> FindPath(Scene& scene, const PathRequest& request);
}
