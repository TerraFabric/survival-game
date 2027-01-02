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

    static glm::vec2 ResolveRotatedBox(glm::vec2 offset, const Obstacle& obstacle, float radius)
    {
        const glm::vec2 local(glm::dot(offset, obstacle.right), glm::dot(offset, obstacle.forward));
        const glm::vec2 result = ResolveBox(local, obstacle.collider.size, radius);

        if (result == local) return offset; // no collision. Turning it back would change it a tiny bit
        return obstacle.right * result.x + obstacle.forward * result.y;
    }

    static Obstacle GetObstacle(Entity entity, const Collider& collider)
    {
        const glm::mat4 matrix = entity.GetWorldMatrix();
        return {collider, glm::vec3(matrix[3]), { matrix[0].x, matrix[0].z}, {matrix[2].x, matrix[2].z}};
    }

    // Where someone has to be instead, or the same position if the don't touch
    static glm::vec3 MoveOut(const Obstacle& obstacle, glm::vec3 position, float radius, float height)
    {
        const Collider& collider = obstacle.collider;
        const glm::vec3 center = obstacle.center;
        if (position.y >= center.y + collider.height || position.y + height <= center.y) return position; // above or below it

        const glm::vec2 offset(position.x - center.x, position.z - center.z);
        glm::vec2 result = offset;
        if(collider.shape == Collider::Shape::Circle)
            result = ResolveCircle(offset, collider.radius, radius);
        else if (collider.shape == Collider::Shape::Box)
            result = ResolveRotatedBox(offset, obstacle, radius);

        if (result == offset) return position;
        return { center.x + result.x, position.y, center.z + result.y}; // y of the vec2 is z in the world
    }

    std::vector<Obstacle> GetObstacles(Scene& scene, const std::function<bool(Entity)>& ignores)
    {
        std::vector<Obstacle> obstacles;
        for (auto [entity, collider] : scene.Each<Collider>())
            if (!ignores || !ignores(entity)) obstacles.push_back(GetObstacle(entity, collider));
        return obstacles;
    }

    bool IsFree(const std::vector<Obstacle>& obstacles, glm::vec3 position, float radius, float height)
    {
        for (const Obstacle& obstacle : obstacles)
            if (MoveOut(obstacle, position, radius, height) != position) return false;
        return true;
    }

    // How far it reaches from its center along this way, which has the length 1
    static float GetExtent(const Obstacle& obstacle, glm::vec2 way)
    {
        const Collider& collider = obstacle.collider;
        if (collider.shape == Collider::Shape::Circle) return collider.radius;
        return (collider.size.x * glm::abs(glm::dot(obstacle.right, way)) + collider.size.y * glm::abs(glm::dot(obstacle.forward, way))) / 2;
    }

    // From the circle to the closest place of the box. It is the only way that the sides of the box don't try already
    static glm::vec2 GetWayToBox(const Obstacle& circle, const Obstacle& box)
    {
        const glm::vec2 offset(circle.center.x - box.center.x, circle.center.z - box.center.z);
        const glm::vec2 local(glm::dot(offset, box.right), glm::dot(offset, box.forward));
        const glm::vec2 half = box.collider.size * 0.5f;
        const glm::vec2 away = local - glm::clamp(local, -half, half);
        return box.right * away.x + box.forward * away.y;
    }

    bool Overlap(const Obstacle& a, const Obstacle& b)
    {
        if (a.center.y >= b.center.y + b.collider.height || b.center.y >= a.center.y + a.collider.height) return false; // above each other

        // Two shapes don't overlap if there is a way along which one ends before the other one starts.
        const bool aIsBox = a.collider.shape == Collider::Shape::Box;
        const bool bIsBox = b.collider.shape == Collider::Shape::Box;
        const glm::vec2 offset(b.center.x - a.center.x, b.center.z - a.center.z);
        std::vector<glm::vec2> ways;
        if (aIsBox) ways.insert(ways.end(), {a.right, a.forward});
        if (bIsBox) ways.insert(ways.end(), {b.right, b.forward});
        if (!aIsBox && !bIsBox) ways.push_back(offset);
        if (aIsBox && !bIsBox) ways.push_back(GetWayToBox(b, a));
        if (!aIsBox && bIsBox) ways.push_back(GetWayToBox(a, b));

        constexpr float tolerance = 0.001f; // or rounding would make neighbors overlap
        for (const glm::vec2& way : ways)
        {
            const float length = glm::length(way);
            if (length < 0.0001f) continue; // the center is inside
            const glm::vec2 straight = way / length;
            if (glm::abs(glm::dot(offset, straight)) > GetExtent(a, straight) + GetExtent(b, straight) - tolerance) return false;
        }
        return true;
    }

    glm::vec3 ResolveCollision(Scene& scene, glm::vec3 position, float radius, float height, const std::function<bool(Entity)>& ignores)
    {
        for (int pass = 0; pass < maxPasses; ++pass)
        {
            const glm::vec3 before = position;
            for (auto [entity, collider] : scene.Each<Collider>())
                if (!ignores || !ignores(entity)) position = MoveOut(GetObstacle(entity, collider), position, radius, height);
            if (position == before) break; // no more collisions
        }
        return position;
    }
}