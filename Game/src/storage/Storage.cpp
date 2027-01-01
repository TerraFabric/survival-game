#include "storage/Storage.h"

#include "storage/StorageTypes.h"

#include <vox/physics/Collision.h>

#include <optional>

const StorageType& GetStorageType(vox::Scene& scene, vox::Entity storage)
{
    return scene.Get<StorageTypes>().Get(storage.Get<Storage>().type);
}

vox::Entity FindThing(vox::Scene& scene, vox::NetworkId id)
{
    for (auto [entity, networked] : scene.Each<vox::Networked>())
        if (networked.id == id) return entity;
    return {};
}

float GetReachOf(vox::Entity thing)
{
    return thing.Has<Storage>() ? storageReach : itemReach;
}

bool IsInReach(vox::Entity player, vox::Entity thing)
{
    if (!player.IsValid()) return false;
    return glm::distance(thing.GetWorldPosition(), player.GetWorldPosition()) <= GetReachOf(thing);
}

static Container* GetContainer(vox::Entity thing)
{
    if (thing.Has<Storage>()) return &thing.Get<Storage>().container;
    if (!thing.Has<GroundItem>()) return nullptr;
    std::optional<Container>& container = thing.Get<GroundItem>().item.container;
    return container ? &*container : nullptr;
}

Container* FindContainerInReach(vox::Scene& scene, vox::Entity player, vox::NetworkId id)
{
    const vox::Entity thing = FindThing(scene, id);
    return thing.IsValid() && IsInReach(player, thing) ? GetContainer(thing) : nullptr;
}

bool IsStationInReach(vox::Scene& scene, vox::Entity player, const std::string& name)
{
    const auto& types = scene.Get<StorageTypes>();
    for (auto [entity, storage] : scene.Each<Storage>())
        if (types.Get(storage.type).station == name && IsInReach(player, entity)) return true;
    return false;
}

void AddCollider(vox::Entity storage, const StorageType& type)
{
    auto& collider = storage.Add<vox::Collider>();
    collider.shape = vox::Collider::Shape::Box;
    collider.size = {type.size.x, type.size.z};
    collider.height = type.size.y;
}
