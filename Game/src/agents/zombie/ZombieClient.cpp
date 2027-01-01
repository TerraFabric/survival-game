#include "agents/zombie/Zombie.h"

#include "shapes/Shapes.h"

#include <vox/network/Client.h>
#include <vox/network/Replication.h>
#include <vox/scene/Components.h>
#include <memory>

// Data of the scene: how players look, until there is a real model.
struct ZombieMeshes
{
    std::shared_ptr<const vox::Mesh> mesh;
};

static void PrepareZombies(vox::Scene& scene, float)
{
    const auto& meshes = scene.Get<ZombieMeshes>();
    for (auto [entity, transform, zombie] : scene.Each<vox::Transform, Zombie>())
    {
        if (entity.Has<vox::MeshRenderer>()) continue;

        entity.Add<vox::MeshRenderer>(meshes.mesh);
    }
}

void AddZombiesToClient(vox::Scene& scene)
{
    const glm::vec3 size(0.8f, 1.8f, 0.8f);
    scene.Add<ZombieMeshes>(CreateBox(size, {0.6f, 0.0f, 0.0f}));

    scene.Get<vox::ClientReplication>().Register<Zombie>();

    // They run in this order.
    scene.AddSystem(PrepareZombies);
}
