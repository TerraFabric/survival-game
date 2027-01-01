#include "items/ItemPlaces.h"

#include "items/Containers.h"
#include "items/ItemTypes.h"
#include "storage/Storage.h"
#include "task/Task.h"

#include <cassert>
#include <utility>

// nullptr if he wears nothing there
static Item* FindWorn(Equipment& equipment, WearSlot slot)
{
    if (int(slot) < 0 || int(slot) >= int(WearSlot::Count)) return nullptr; // from the network it can be any number
    std::optional<Item>& worn = equipment.worn[int(slot)];
    return worn ? &*worn : nullptr;
}

Container* FindContainer(const Reach& reach, const ContainerPlace& place)
{
    if (place.world != 0) return FindContainerInReach(reach.scene, reach.player, place.world);
    Item* worn = FindWorn(reach.equipment, place.worn);
    return worn && worn->container ? &*worn->container : nullptr;
}

// Whatever the type is
static const Item* FindAnyItem(const Reach& reach, const ItemPlace& place)
{
    if (place.IsInHands()) return reach.equipment.hands ? &*reach.equipment.hands : nullptr;
    if (place.IsWorn()) return FindWorn(reach.equipment, *place.worn);
    if (!place.index) return nullptr; // in the world, but it doesn't say which one
    const Container* container = FindContainer(reach, *place.GetContainer());
    return container && *place.index < container->items.size() ? &container->items[*place.index] : nullptr;
}

const Item* FindItem(const Reach& reach, const ItemPlace& place)
{
    const Item* item = FindAnyItem(reach, place);
    return item && item->type == place.type ? item : nullptr;
}

Item TakeOut(const Reach& reach, const ItemPlace& place, int count)
{
    const Item* found = FindItem(reach, place);
    assert(found && count >= 1 && count <= found->count);
    Item taken = *found; // with everything that is inside
    taken.count = static_cast<std::uint16_t>(count);
    const auto left = static_cast<std::uint16_t>(found->count - count);

    if (place.IsInHands())
    {
        reach.equipment.hands->count = left;
        if (left == 0) reach.equipment.hands.reset();
    }
    else if (place.IsWorn())
        reach.equipment.worn[int(*place.worn)].reset(); // always one
    else
    {
        std::vector<Item>& items = FindContainer(reach, *place.GetContainer())->items;
        items[*place.index].count = left;
        if (left == 0) items.erase(items.begin() + *place.index);
    }
    return taken;
}

int GetRoomIn(const Reach& reach, const ContainerPlace& place, const Item& pile)
{
    const Container* container = FindContainer(reach, place);
    return container ? GetRoomFor(reach.scene.Get<ItemTypes>(), *container, pile) : 0;
}

int PutInto(const Reach& reach, const ContainerPlace& place, Item& pile)
{
    const int count = GetRoomIn(reach, place, pile);
    if (count == 0) return 0;
    Item part = pile;
    part.count = static_cast<std::uint16_t>(count);
    pile.count -= part.count;
    Store(reach.scene.Get<ItemTypes>(), *FindContainer(reach, place), std::move(part));
    return count;
}

float GetSeconds(vox::Scene& scene, const Skills&, const Moods&, const EatTask& task)
{
    const std::vector<ItemType>& types = scene.Get<ItemTypes>().GetAll();
    if (task.item.type >= types.size() || !types[task.item.type].meal) return 0; // from the network it can be anything. FinishTask says no to it
    const bool inBackpack = task.ground == 0 && task.item.world == 0 && task.item.worn == WearSlot::Back;
    return types[task.item.type].meal->seconds + (inBackpack ? secondsFromBackpack : 0);
}
