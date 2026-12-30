#include "vox/rendering/DrawData.h"

#include <glm/gtc/matrix_access.hpp>

namespace vox
{
    bool IsInView(const glm::mat4 &toScreen, glm::vec3 middle, float radius)
    {
        // On the screen, x, y and z are all from -w to w. Each of those 6 borders is a plane in the world.
        const glm::vec4 w = glm::row(toScreen, 3);
        for (int axis = 0; axis < 3; ++axis)
            for (float side : {-1.0f, 1.0f})
            {
                const glm::vec4 plane = w + side * glm::row(toScreen, axis);
                if (glm::dot(plane, glm::vec4(middle, 1)) < -radius * glm::length(glm::vec3(plane))) return false;
            }
        return true;
    }
}
