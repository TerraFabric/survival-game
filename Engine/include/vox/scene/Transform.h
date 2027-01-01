#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace vox
{
    // Components are plain data. The logic is in the systems, see Scene.
    struct Transform
    {
        // Relative to the parent, if it has one. See Entity::GetWorldPosition for the place in the world.
        glm::vec3 localPosition{0}; // x is right, y is up, z is towards the camera
        glm::vec3 localRotation{0}; // turned around x, y and z, in radians

        static constexpr const char* name = "vox::Transform";
        void Fields(auto& fields) { fields(localPosition, localRotation); }

        glm::mat4 GetMatrix() const
        {
            // There is no scaling for now.
            glm::mat4 matrix = glm::translate(glm::mat4(1.0f), localPosition);
            if (localRotation == glm::vec3(0)) return matrix; // most things aren't turned, and this is called very often

            // What is written last turns it first: around x, then y, then z
            matrix = glm::rotate(matrix, localRotation.z, glm::vec3(0, 0, 1));
            matrix = glm::rotate(matrix, localRotation.y, glm::vec3(0, 1, 0));
            return glm::rotate(matrix, localRotation.x, glm::vec3(1, 0, 0));
        }
    };
}
