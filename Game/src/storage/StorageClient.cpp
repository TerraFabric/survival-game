#include "storage/StorageClient.h"

#include "items/ItemClient.h"
#include "items/ItemTypes.h"
#include "storage/StorageTypes.h"
#include "ui/ArtClient.h"

#include <vox/assets/Assets.h>
#include <vox/network/Client.h>
#include <vox/scene/Components.h>

#include <algorithm>
#include <memory>
#include <utility>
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
    const vox::NetworkId open = scene.Get<OpenContainer>().id;
    const vox::Entity player = FindOwnPlayer(scene);
    const vox::Entity marked = FindMarkedStorage(scene);
    for (auto [entity, networked, storage, renderer] : scene.Each<vox::Networked, Storage, vox::MeshRenderer>())
    {
        renderer.highlight = networked.id == open ? openHighlight : 0;
        if (entity == marked) renderer.highlight = IsInReach(player, entity) ? nearHighlight : farHighlight;
    }
}

// Furniture first, then backpacks, then clothes with pockets: many trousers must not hide a backpack.
static int GetRank(vox::Scene& scene, vox::Entity container)
{
    if (container.Has<Storage>()) return 0;
    return scene.Get<ItemTypes>().Get(container.Get<GroundItem>().item.type).wear == WearSlot::Back ? 1 : 2;
}

std::vector<vox::Entity> FindContainersInReach(vox::Scene& scene, vox::Entity player)
{
    std::vector<vox::Entity> found;
    for (auto [entity, networked] : scene.Each<vox::Networked>())
    {
        const bool isBag = entity.Has<GroundItem>() && scene.Get<ItemTypes>().Get(entity.Get<GroundItem>().item.type).holds > 0;
        if ((isBag || entity.Has<Storage>()) && IsInReach(player, entity)) found.push_back(entity);
    }
    const auto getOrder = [&](vox::Entity container) { return std::pair(GetRank(scene, container), container.Get<vox::Networked>().id); };
    std::sort(found.begin(), found.end(), [&](vox::Entity a, vox::Entity b) { return getOrder(a) < getOrder(b); });
    return found;
}

void LookInto(vox::Scene& scene, vox::NetworkId id)
{
    auto& open = scene.Get<OpenContainer>();
    if (open.id == id) return;
    open = {id};
    scene.Get<vox::Client>().Send(LookIntoMessage{id});
}

// Into our copy of the entity. Then the rules of ItemPlaces.h work here as on the server.
static void ReceiveContainer(vox::Scene& scene, const ContainerMessage& message)
{
    auto& open = scene.Get<OpenContainer>();
    if (message.id != open.id) return; // he looks into another one by now
    vox::Entity thing = FindThing(scene, message.id);
    if (!thing.IsValid()) return;
    if (thing.Has<Storage>()) thing.Get<Storage>().container = message.container;
    if (thing.Has<GroundItem>()) thing.Get<GroundItem>().item.container = message.container;
    open.known = true;
}

void AddStorageToClient(vox::Scene& scene, vox::Assets& assets)
{
    auto& meshes = scene.Add<StorageMeshes>().meshes;
    for (const StorageType& type : scene.Get<StorageTypes>().GetAll())
    {
        meshes.push_back(assets.GetMesh(type.mesh));
        CheckPicture(scene, type.icon); // now, and not when someone opens it
    }
    scene.Add<OpenContainer>();
    scene.Get<vox::ClientReplication>().Register<Storage>();
    scene.Get<vox::Client>().On<ContainerMessage>([&scene](const ContainerMessage& message) { ReceiveContainer(scene, message); });

    scene.AddSystem(PrepareStorages);
    scene.AddSystem(HighlightStorage);
}
