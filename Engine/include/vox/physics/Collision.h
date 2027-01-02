#pragma once

#include "vox/scene/Scene.h"

#include <functional>
#include <glm/glm.hpp>
#include <vector>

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

    // A Collider and where it is in the world. To ask many times at once, collect them first: that is the slow part
    struct Obstacle
    {
        Collider collider;
        glm::vec3 center{0};
        glm::vec2 right{1, 0};      // where x of the collider points to in the world
        glm::vec2 forward{0, 1};    // and its z
    };

    std::vector<Obstacle> GetObstacles(Scene& scene, const std::function<bool(Entity)>& ignores = {}); // all colliders, without those for which "ignores" says yes
    bool IsFree(const std::vector<Obstacle>& obstacles, glm::vec3 position, float radius, float height); // does someone fit here?

    bool Overlap(const Obstacle& a, const Obstacle& b); // is one of them in the other? Not if they only touch

    // Moves the position out of all colliders, and returns the new position
    glm::vec3 ResolveCollision(Scene& scene, glm::vec3 position, float radius, float height, const std::function<bool(Entity)>& ignores = {});
}