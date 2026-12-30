#pragma once

#include "vox/scene/Scene.h"

#include <glm/glm.hpp>

namespace vox
{
    struct Collider
    {
        enum class Shape
        {
            Circle,
            Box
        };

        Shape shape = Shape::Circle;

        float radius = 0.5f;
        float height = 2.0f;

        glm::vec2 size{1.0f, 1.0f}; // for box shape
    };

    glm::vec3 ResolveCollision(Scene& scene, glm::vec3 position, float radius, float height);
}