#include "items/Item.h"

#include "items/ItemTypes.h"

Item CreateItem(const ItemTypes& types, const std::string& id, std::uint16_t count)
{
    Item item{types.GetNumber(id), count};
    const float holds = types.Get(item.type).holds;
    if (holds > 0) item.container = Container{holds};
    return item;
}

vox::Entity FindGroundItem(vox::Scene& scene, vox::NetworkId id)
{
    for (auto [entity, networked, groundItem] : scene.Each<vox::Networked, GroundItem>())
        if (networked.id == id) return entity;
    return {};
}