#include "vox/scene/Raycast.h"

#include "vox/scene/Components.h"

#include <algorithm>
#include <limits>

namespace vox
{
    static constexpr float infinity = std::numeric_limits<float>::infinity();

    // How far along the line it enters a box around the middle of the world. Infinity if it misses the box.
    static float GetDistance(glm::vec3 origin, glm::vec3 direction, glm::vec3 size)
    {
        float enter = 0, leave = infinity;
        for (int axis = 0; axis < 3; ++axis)
        {
            const float half = size[axis] / 2;
            if (glm::abs(direction[axis]) < 0.00001f) // it runs along these two sides, so it is between them or not
            {
                if (glm::abs(origin[axis]) > half) return infinity;
                continue;
            }
            const float a = (-half - origin[axis]) / direction[axis];
            const float b = (half - origin[axis]) / direction[axis];
            enter = std::max(enter, std::min(a, b)); // it is inside when it is between the sides of all three axes
            leave = std::min(leave, std::max(a, b));
        }
        return enter <= leave ? enter : infinity;
    }

    // Can the line hit it at all? A ball around its place, large enough for its box however it is turned.
    // Most things are far from the line, and this is much cheaper than their matrix.
    static bool IsNearLine(const Entity& entity, const Mesh& mesh, const MouseRay& ray)
    {
        const float radius = glm::length(mesh.GetMiddle()) + glm::length(mesh.GetSize()) / 2; // GetRadius is smaller than the corners of the box
        const glm::vec3 way = entity.GetWorldPosition() - ray.origin;
        const glm::vec3 beside = way - ray.direction * glm::dot(way, ray.direction); // the short way from the line to its place
        return glm::dot(beside, beside) <= radius * radius;
    }

    Entity Raycast(Scene& scene, const MouseRay& ray, const std::function<bool(Entity)>& counts)
    {
        Entity closest;
        float closestDistance = infinity;
        for (auto [entity, transform, renderer] : scene.Each<Transform, MeshRenderer>())
        {
            if (!renderer.mesh || !IsNearLine(entity, *renderer.mesh, ray) || !counts(entity)) continue; // the cheap question first

            // Turn the line instead of the box, then the sides of the box are straight.
            const glm::mat4 toBox = glm::inverse(entity.GetWorldMatrix());
            const glm::vec3 origin = glm::vec3(toBox * glm::vec4(ray.origin, 1)) - renderer.mesh->GetMiddle();
            const glm::vec3 direction = glm::vec3(toBox * glm::vec4(ray.direction, 0)); // 0: a direction has no place

            const float distance = GetDistance(origin, direction, renderer.mesh->GetSize());
            if (distance >= closestDistance) continue;
            closest = entity;
            closestDistance = distance;
        }
        return closest;
    }
}