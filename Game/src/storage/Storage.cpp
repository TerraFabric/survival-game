#include "storage/Storage.h"

#include "items/ItemTypes.h"
#include "storage/Carry.h"
#include "storage/StorageTypes.h"
#include "task/Task.h"
#include "building/Building.h"

#include <vox/physics/Collision.h>

#include <algorithm>
#include <optional>
#include <utility>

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
    if (thing.Has<Building>()) return buildingReach;
    return thing.Has<Storage>() || thing.Has<Blueprint>() ? storageReach : itemReach;
}

bool IsInReach(vox::Entity player, vox::Entity thing)
{
    if (!player.IsValid() || thing.Has<CarriedBy>()) return false; // nobody opens what someone carries
    return glm::distance(thing.GetWorldPosition(), player.GetWorldPosition()) <= GetReachOf(thing);
}

static Container* GetContainer(vox::Entity thing)
{
    if (!thing.Has<Storage>() && !thing.Has<GroundItem>()) return nullptr;
    std::optional<Container>& container = thing.Has<Storage>() ? thing.Get<Storage>().container : thing.Get<GroundItem>().item.container;
    return container ? &*container : nullptr;
}

Container* FindContainerInReach(vox::Scene& scene, vox::Entity player, vox::NetworkId id)
{
    const vox::Entity thing = FindThing(scene, id);
    return thing.IsValid() && IsInReach(player, thing) ? GetContainer(thing) : nullptr;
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
        const bool isChest = entity.Has<Storage>() && GetStorageType(scene, entity).holds > 0;
        if ((isBag || isChest) && IsInReach(player, entity)) found.push_back(entity);
    }
    const auto getOrder = [&](vox::Entity container) { return std::pair(GetRank(scene, container), container.Get<vox::Networked>().id); };
    std::sort(found.begin(), found.end(), [&](vox::Entity a, vox::Entity b) { return getOrder(a) < getOrder(b); });
    return found;
}

bool IsStationInReach(vox::Scene& scene, vox::Entity player, const std::string& name)
{
    const auto& types = scene.Get<StorageTypes>();
    for (auto [entity, storage] : scene.Each<Storage>())
        if (types.Get(storage.type).station == name && IsInReach(player, entity)) return true;
    return false;
}

float GetSeconds(vox::Scene& scene, const Skills&, const Moods&, const DrinkTask& task)
{
    const vox::Entity source = FindThing(scene, task.source); // from the network it can be anything. FinishTask says no to it
    if (!source.IsValid() || !source.Has<Storage>()) return 0;
    const std::optional<Meal>& drink = GetStorageType(scene, source).drink;
    return drink ? drink->seconds : 0;
}

void AddCollider(vox::Entity storage, const StorageType& type)
{
    auto& collider = storage.Add<vox::Collider>();
    collider.shape = vox::Collider::Shape::Box;
    collider.size = {type.size.x, type.size.z};
    collider.height = type.size.y;
}
