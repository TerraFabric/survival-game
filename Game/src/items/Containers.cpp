#include "items/Containers.h"

#include "items/ItemTypes.h"

#include <algorithm>
#include <cassert>
#include <utility>

float GetWeight(const ItemTypes& types, const Item& item)
{
    const float own = types.Get(item.type).weight * item.count;
    return item.container ? own + GetWeight(types, *item.container) : own;
}

float GetWeight(const ItemTypes& types, const Container& container)
{
    float weight = 0;
    for (const Item& item : container.items) weight += GetWeight(types, item);
    return weight;
}

int GetRoomFor(const ItemTypes& types, const Container& container, const Item& item)
{
    if (types.Get(item.type).isBulky) return 0;

    const float free = container.maxWeight - GetWeight(types, container);
    const float weightOfOne = GetWeight(types, item) / item.count;
    const int fits = static_cast<int>(free / weightOfOne + 0.01f); // or 100 nails of 0.01 kg wouldn't be 1 kg, because of rounding
    return std::clamp(fits, 0, static_cast<int>(item.count));
}

void Store(const ItemTypes& types, Container& container, Item item)
{
    assert(GetRoomFor(types, container, item) == item.count);

    // Onto a pile of the same type. Things with a container stay apart, each has something else inside.
    for (Item& other : container.items)
        if (other.type == item.type && !item.container)
        {
            other.count += item.count;
            return;
        }
    container.items.push_back(std::move(item));
}