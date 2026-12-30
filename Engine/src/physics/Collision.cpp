#include "vox/physics/Collision.h"

namespace vox
{
    static constexpr int maxPasses = 4;

    static glm::vec2 ResolveCircle(glm::vec2 offset, float obstacleRadius, float radius)
    {
        const float distance = glm::length(offset);
        const float minDistance = obstacleRadius + radius;

        if (distance >= minDistance) return offset; // no collision

        const glm::vec2 direction = distance > 0.0f ? offset / distance : glm::vec2(1.0f, 0.0f); // avoid division by zero
        return direction * minDistance;
    }

    static glm::vec2 ResolveBox(glm::vec2 offset, glm::vec2 size, float radius)
    {
        const glm::vec2 half = size * 0.5f;
        const glm::vec2 nearest = glm::clamp(offset, -half, half);
        const glm::vec2 away = offset - nearest;
        const float distance = glm::length(away);

        if (distance >= radius) return offset; // no collision
        if (distance > 0.0f) return nearest + away / distance * radius; // outside, but too close

        // His center is inside of the box: out through the closest side
        const glm::vec2 missing = half - glm::abs(offset);
        if (missing.x < missing.y)
            offset.x = offset.x < 0.0f ? -half.x - radius : half.x + radius;
        else
            offset.y = offset.y < 0.0f ? -half.y - radius : half.y + radius;
        return offset;
    }

    static glm::vec2 ResolveRotatedBox(glm::vec2 offset, glm::vec2 size, float radius, const glm::mat4& matrix)
    {
        const glm::vec2 right(matrix[0].x, matrix[0].z);    // where x of the box points to in the world
        const glm::vec2 forward(matrix[2].x, matrix[2].z);   // and its z

        const glm::vec2 local(glm::dot(offset, right), glm::dot(offset, forward));
        const glm::vec2 result = ResolveBox(local, size, radius);

        if (result == local) return offset;  // no collision. Turning it back would change it a tiny bit
        return right * result.x + forward * result.y;
    }

    // Moves the position out of all colliders, and returns the new position.
    glm::vec3 ResolveCollision(Scene& scene, glm::vec3 position, float radius, float height)
    {
        for (int pass = 0; pass < maxPasses; ++pass)
        {
            bool moved = false;
            for (auto [entity, collider] : scene.Each<Collider>())
            {
                const glm::vec3 center = entity.GetWorldPosition();

                if (position.y >= center.y + collider.height || position.y + height <= center.y) continue; // no collision in the y axis

                const glm::vec2 offset(position.x - center.x, position.z - center.z);

                glm::vec2 result = offset;
                if (collider.shape == Collider::Shape::Circle)
                    result = ResolveCircle(offset, collider.radius, radius);
                else if (collider.shape == Collider::Shape::Box)
                    result = ResolveRotatedBox(offset, collider.size, radius, entity.GetWorldMatrix());

                if (result == offset) continue; // no collision

                position.x = center.x + result.x;
                position.z = center.z + result.y; // y of the vec2 is z in the world

                moved = true;
            }

            if (!moved) break; // no more collisions
        }

        return position;
    }
}