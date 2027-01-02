#include "items/Equipment.h"

#include "items/Containers.h"
#include "skills/Skills.h"

#include <algorithm>
#include <cassert>
#include <utility>

bool HasFreeHands(const Equipment& equipment)
{
    return !equipment.hands && equipment.furnitureWeight == 0;
}

float GetLoad(const ItemTypes& types, const Equipment& equipment, float mostWeight)
{
    if (equipment.furnitureWeight > 0) return equipment.furnitureWeight / mostWeight;
    if (!equipment.hands || !types.Get(equipment.hands->type).isBulky) return 0;
    return GetWeight(types, *equipment.hands) / mostWeight;
}

Equipment CreateStartEquipment(const ItemTypes& types)
{
    Equipment equipment;
    equipment.maxWeightInHands = GetMaxWeightInHands(0);
    Wear(types, equipment, CreateItem(types, "jeans")); // or he couldn't take a single nail
    return equipment;
}

static int GetRoomInHands(const ItemTypes& types, const Equipment& equipment, const Item& pile)
{
    const ItemType& type = types.Get(pile.type);
    if (equipment.furnitureWeight > 0) return 0;
    if (type.equippable) return equipment.hands ? 0 : 1; // one tool
    if (!type.isBulky) return 0; // nobody holds 50 nails

    if (equipment.hands && equipment.hands->type != pile.type) return 0; // his hands are full
    const int held = equipment.hands ? equipment.hands->count : 0;
    const int most = std::max(1, static_cast<int>(equipment.maxWeightInHands / type.weight)); // he can always drag one along, also when he is weak
    return std::clamp<int>(most - held, 0, pile.count);
}

static GrabTarget FindContainer(const ItemTypes& types, const Equipment& equipment, const Item& pile)
{
    for (int i = 0; i < int(WearSlot::Count); ++i)
    {
        const std::optional<Item>& worn = equipment.worn[i];
        if (!worn || !worn->container) continue; // nothing there, or something like a hat
        if (const int count = GetRoomFor(types, *worn->container, pile))
            return {GrabPlace::Container, count, static_cast<WearSlot>(i)};
    }
    return {};
}

GrabTarget FindGrabTarget(const ItemTypes& types, const Equipment& equipment, const Item& pile)
{
    if (const int count = GetRoomInHands(types, equipment, pile)) return {GrabPlace::Hands, count};
    return FindContainer(types, equipment, pile);
}

static void HoldInHands(Equipment& equipment, const Item& item)
{
    if (equipment.hands)
        equipment.hands->count += item.count; // more of the same, FindGrabTarget has checked it
    else
        equipment.hands = item;
}

int GrabFrom(const ItemTypes& types, Equipment& equipment, Item& pile)
{
    int taken = 0;
    while (pile.count > 0)
    {
        const GrabTarget target = FindGrabTarget(types, equipment, pile);
        if (target.place == GrabPlace::Nowhere) break;

        Item part = pile;
        part.count = static_cast<std::uint16_t>(target.count);
        if (target.place == GrabPlace::Hands) HoldInHands(equipment, part);
        if (target.place == GrabPlace::Container) Store(types, *equipment.worn[int(target.slot)]->container, part);

        pile.count -= part.count;
        taken += part.count;
    }
    return taken;
}

std::optional<WearSlot> FindStowSlot(const ItemTypes& types, const Equipment& equipment)
{
    if (!equipment.hands) return {};
    const GrabTarget target = FindContainer(types, equipment, *equipment.hands); // none for something bulky
    if (target.place == GrabPlace::Nowhere) return {};
    return target.slot;
}

bool NeedsStow(const ItemTypes& types, const Equipment& equipment, const Item& pile)
{
    if (!types.Get(pile.type).isBulky || FindGrabTarget(types, equipment, pile).place != GrabPlace::Nowhere) return false;
    return FindStowSlot(types, equipment).has_value(); // then his hands are empty
}

std::optional<Item> Wear(const ItemTypes& types, Equipment& equipment, Item item)
{
    const std::optional<WearSlot> slot = types.Get(item.type).wear;
    assert(slot && item.count == 1);
    return std::exchange(equipment.worn[int(*slot)], std::move(item));
}
