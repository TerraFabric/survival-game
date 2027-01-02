#include "storage/Storage.h"

#include "items/ItemClient.h"
#include "items/ItemTypes.h"
#include "storage/Carry.h"
#include "storage/StorageTypes.h"
#include "ui/ArtClient.h"

#include <vox/assets/Assets.h>
#include <vox/network/Client.h>
#include <vox/scene/Components.h>

#include <memory>
#include <vector>

static constexpr float nearHighlight = 1;
static constexpr float farHighlight = 0.6f; // he would have to walk there
static constexpr float openHighlight = 0.6f;

// Data of the scene
struct StorageMeshes
{
    std::vector<std::shared_ptr<const vox::Mesh>> meshes; // in the order of StorageTypes
};

// System: the replication brings the furniture, but not how it looks and that it is solid.
static void PrepareStorages(vox::Scene& scene, float)
{
    for (auto [entity, storage] : scene.Each<Storage>())
    {
        if (entity.Has<vox::MeshRenderer>()) continue; // done
        entity.Add<vox::MeshRenderer>(scene.Get<StorageMeshes>().meshes.at(storage.type));
        AddCollider(entity, GetStorageType(scene, entity));
    }
}

// What the player thinks about now: what is in the menu, or what is under the mouse.
static vox::Entity FindMarkedStorage(vox::Scene& scene)
{
    const auto& menu = scene.Get<ItemMenu>();
    return menu.IsOpen() ? menu.storage : FindPointedStorage(scene);
}

// System: that one gets an outline, and the one that he looks into. What lies on the ground has its own, in ItemClient.cpp.
static void HighlightStorage(vox::Scene& scene, float)
{
    const vox::NetworkId open = scene.Get<Inventory>().openContainer;
    const vox::Entity player = FindOwnPlayer(scene);
    const vox::Entity marked = FindMarkedStorage(scene);
    for (auto [entity, networked, storage, renderer] : scene.Each<vox::Networked, Storage, vox::MeshRenderer>())
    {
        renderer.highlight = networked.id == open ? openHighlight : 0;
        if (entity == marked) renderer.highlight = IsInReach(player, entity) ? nearHighlight : farHighlight;
    }
}

// Into our copy of the entity. Then the rules of ItemPlaces.h work here as on the server.
static void ReceiveContainer(vox::Scene& scene, const ContainerMessage& message)
{
    vox::Entity thing = FindThing(scene, message.id);
    if (!thing.IsValid()) return;
    if (thing.Has<Storage>()) thing.Get<Storage>().container = message.container;
    if (thing.Has<GroundItem>()) thing.Get<GroundItem>().item.container = message.container;
}

void AddStorageToClient(vox::Scene& scene, vox::Assets& assets)
{
    auto& meshes = scene.Add<StorageMeshes>().meshes;
    for (const StorageType& type : scene.Get<StorageTypes>().GetAll())
    {
        meshes.push_back(assets.GetMesh(type.mesh));
        CheckPicture(scene, type.icon); // now, and not when someone opens it
    }
    scene.Get<vox::ClientReplication>().Register<Storage>();
    scene.Get<vox::Client>().On<ContainerMessage>([&scene](const ContainerMessage& message) { ReceiveContainer(scene, message); });

    scene.AddSystem("PrepareStorages", PrepareStorages);
    AddCarryToClient(scene);
    scene.AddSystem("HighlightStorage", HighlightStorage);
}
