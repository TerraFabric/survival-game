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
            glm::mat4 translation = glm::translate(glm::mat4(1.0f), localPosition);
            glm::mat4 rotationX = glm::rotate(glm::mat4(1.0f), localRotation.x, glm::vec3(1, 0, 0));
            glm::mat4 rotationY = glm::rotate(glm::mat4(1.0f), localRotation.y, glm::vec3(0, 1, 0));
            glm::mat4 rotationZ = glm::rotate(glm::mat4(1.0f), localRotation.z, glm::vec3(0, 0, 1));
            glm::mat4 rotationMatrix = rotationZ * rotationY * rotationX;
            glm::mat4 scaleMatrix = glm::scale(glm::mat4(1.0f), glm::vec3(1.0f)); // No scaling for now

            return translation * rotationMatrix * scaleMatrix;
        }
    };
}
