#include "storage/Storage.h"

#include <vox/physics/Collision.h>

#include <iterator>

const StorageInfo& GetInfo(StorageType type)
{
    static const StorageInfo infos[] = {
        // in the order of StorageType
        {"Crate", "icon_crate_small", 40, {1, 0.8f, 0.8f}, {0.52f, 0.37f, 0.22f}},
        {"Wardrobe", "icon_wardrobe_small", 60, {1.4f, 2, 0.7f}, {0.40f, 0.26f, 0.17f}},
        {"Workbench", "icon_hammer_small", 20, {1.6f, 0.85f, 0.7f}, {0.66f, 0.49f, 0.31f}, "workbench"},
    };
    static_assert(std::size(infos) == std::size_t(StorageType::Count));
    return infos[int(type)];
}

bool IsStation(const std::string& name)
{
    for (int i = 0; i < int(StorageType::Count); ++i)
        if (GetInfo(static_cast<StorageType>(i)).station == name) return true;
    return false;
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
    for (auto [entity, storage] : scene.Each<Storage>())
        if (GetInfo(storage.type).station == name && IsInReach(player, entity)) return true;
    return false;
}

void AddCollider(vox::Entity storage)
{
    const glm::vec3 size = GetInfo(storage.Get<Storage>().type).size;
    auto& collider = storage.Add<vox::Collider>();
    collider.shape = vox::Collider::Shape::Box;
    collider.size = {size.x, size.z};
    collider.height = size.y;
}
