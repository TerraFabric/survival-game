#include "storage/StorageClient.h"

#include "items/ItemTypes.h"
#include "shapes/Shapes.h"
#include "ui/ArtClient.h"

#include <vox/network/Client.h>
#include <vox/scene/Components.h>

#include <algorithm>

static constexpr float openHighlight = 0.6f;

// System: the replication brings the furniture, but not how it looks and that it is solid.
static void PrepareStorages(vox::Scene& scene, float)
{
    for (auto [entity, storage] : scene.Each<Storage>())
    {
        if (entity.Has<vox::MeshRenderer>()) continue; // done
        const StorageInfo& info = GetInfo(storage.type);
        entity.Add<vox::MeshRenderer>(CreateBox(info.size, info.color));
        AddCollider(entity);
    }
}

// System: the one that he looks into gets an outline. What lies on the ground has its own, in ItemClient.cpp.
static void HighlightOpenStorage(vox::Scene& scene, float)
{
    const vox::NetworkId open = scene.Get<OpenContainer>().id;
    for (auto [entity, networked, storage, renderer] : scene.Each<vox::Networked, Storage, vox::MeshRenderer>())
        renderer.highlight = networked.id == open ? openHighlight : 0;
}

std::vector<vox::Entity> FindContainersInReach(vox::Scene& scene, vox::Entity player)
{
    std::vector<vox::Entity> found;
    for (auto [entity, networked] : scene.Each<vox::Networked>())
    {
        const bool isBag = entity.Has<GroundItem>() && scene.Get<ItemTypes>().Get(entity.Get<GroundItem>().item.type).holds > 0;
        if ((isBag || entity.Has<Storage>()) && IsInReach(player, entity)) found.push_back(entity);
    }
    std::sort(found.begin(), found.end(), [](vox::Entity a, vox::Entity b) { return a.Get<vox::Networked>().id < b.Get<vox::Networked>().id; });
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
    for (auto [entity, networked] : scene.Each<vox::Networked>())
    {
        if (networked.id != message.id) continue;
        if (entity.Has<Storage>()) entity.Get<Storage>().container = message.container;
        if (entity.Has<GroundItem>()) entity.Get<GroundItem>().item.container = message.container;
        open.known = true;
    }
}

void AddStorageToClient(vox::Scene& scene)
{
    for (int i = 0; i < int(StorageType::Count); ++i) CheckPicture(scene, GetInfo(static_cast<StorageType>(i)).icon);
    scene.Add<OpenContainer>();
    scene.Get<vox::ClientReplication>().Register<Storage>();
    scene.Get<vox::Client>().On<ContainerMessage>([&scene](const ContainerMessage& message) { ReceiveContainer(scene, message); });

    scene.AddSystem(PrepareStorages);
    scene.AddSystem(HighlightOpenStorage);
}
