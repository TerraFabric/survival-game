#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <memory>

#include "vox/rendering/Mesh.h"
#include "vox/scene/Transform.h"

namespace vox
{
    // The components of the picture. A server doesn't have them, only Transform.
    struct Camera
    {
        enum class Type
        {
            Perspective,
            Orthographic
        };

        Type type = Type::Orthographic;     // perspective or orthographic

        float fov = glm::radians(60.0f);    // perspective only, field of view in radians
        float pixelsPerUnit = 18;           // orthographic only, how many pixels correspond to one unit in the world
        float zoom = 0;                     // orthographic only, makes the pixels of the picture larger or smaller, in window pixels

        float nearPlane = 0.1f;
        float farPlane = 1000.0f;

        glm::mat4 GetProjection(glm::ivec2 pictureSize) const
        {
            const glm::vec2 size(pictureSize);

            if (type == Type::Perspective)
                return glm::perspective(fov, size.x / size.y, nearPlane, farPlane);

            const glm::vec2 half = size / pixelsPerUnit * 0.5f;
            return glm::ortho(-half.x, half.x, -half.y, half.y, nearPlane, farPlane);
        }
    };

    // Lights up what is around it, such as a lamp or a fire. Without shadows, it shines through walls.
    // To put it somewhere on an object, give it to a child of that object.
    struct Light
    {
        enum class Type
        {
            Point, // in all directions
            Spot   // only in a cone, such as a flashlight. Without rotation it points to -z, like a camera
        };

        Type type = Type::Point;

        glm::vec3 color{1.0f, 0.75f, 0.45f}; // above 1 is stronger
        float range = 6;                     // in units, where the light ends
        float angle = glm::radians(45.0f);  // spot only, in radians, how wide the cone is
        bool castsShadows = false;           // costs little while nothing moves around it, but only some lights can have them, see LightShadows.h
    };

    struct MeshRenderer
    {
        std::shared_ptr<const Mesh> mesh; // many entities can share one, so nobody may change it
        std::shared_ptr<const Mesh> shadowMesh; // what puts the shadow, if that isn't the mesh itself. Such as the whole wall, when only a part of it is shown
        bool edgeLines = true;            // off for leaves, or every leaf gets an outline
        bool castsShadows = true;         // off for a lamp with a Light inside of it, or it blocks its own light
        bool keepsBrightness = false;     // Environment::fieldOfView doesn't make it darker, such as our own player
        float highlight = 0;             // a bright outline, such as for what the mouse is on. 1 is the strongest
        glm::vec4 color{1};              // multiplied with the colors of the mesh. With a last number below 1 it is see-through, and 0 can't be seen
        glm::vec4 hiddenColor{0};        // where something is in front of it, its shape shows in this color. With a last number of 0 it doesn't
    };
}
