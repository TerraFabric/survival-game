#include "map/Map.h"

#include "shapes/Shapes.h"

#include <vox/physics/Collision.h>
#include <vox/scene/Components.h>

void AddMapMeshes(vox::Scene& scene)
{
    for (auto [entity, collider] : scene.Each<vox::Collider>())
    {
        const bool isBox = collider.shape == vox::Collider::Shape::Box;
        const glm::vec2 size = isBox ? collider.size : glm::vec2(collider.radius * 2);
        entity.Add<vox::MeshRenderer>(CreateBox({size.x, collider.height, size.y}, {0.5f, 0.45f, 0.4f}));
    }
}