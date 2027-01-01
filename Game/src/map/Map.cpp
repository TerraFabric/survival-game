#include "map/Map.h"

#include <vox/physics/Collision.h>

static void CreateWall(vox::Scene& scene, glm::vec3 position, float angle, glm::vec2 size)
{
    auto entity = scene.CreateEntity();
    entity.Get<vox::Transform>().localPosition = position;
    entity.Get<vox::Transform>().localRotation.y = glm::radians(angle);

    auto& collider = entity.Add<vox::Collider>();
    collider.shape = vox::Collider::Shape::Box;
    collider.size = size;
}

void BuildMap(vox::Scene& scene)
{
    CreateWall(scene, {-4, 0, 3}, 30, {4, 1});
}