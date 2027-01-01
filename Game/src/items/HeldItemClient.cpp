#include "items/Equipment.h"
#include "items/ItemClient.h"
#include "items/ItemTypes.h"

#include <vox/scene/Components.h>

#include <glm/gtc/constants.hpp>
#include <vector>

static constexpr float layerHeight = 0.16f; // from one plank to the one on top of it. With less they look like one thick plank

// Component: the entities that show what a player holds, one for each piece. They are children of the player, so they move with him.
struct HeldItemModels
{
    std::vector<vox::Entity> entities; // as many as he ever held at once, the others are switched off
};

glm::vec3 GetPieceOffset(int index)
{
    return {index % 2 * 0.12f, index * layerHeight, 0}; // not quite straight
}

// index: 0 for the first piece, 1 for the one on top of it, and so on.
static void PlaceInHands(vox::Transform& transform, const ItemType& type, int index)
{
    if (type.isBulky)
    {
        transform.localPosition = glm::vec3(0, 0.7f, 0.5f) + GetPieceOffset(index); // across in front of him
        transform.localRotation = {0, 0, 0};
    }
    else
    {
        transform.localPosition = {0.5f, 0.9f, 0.1f}; // upright next to him, the blade to the right
        transform.localRotation = {glm::half_pi<float>(), 0, glm::half_pi<float>()};
    }
}

vox::Entity CreateModel(vox::Scene& scene, vox::Entity parent)
{
    auto model = scene.CreateEntity();
    model.SetParent(parent);
    model.Add<vox::MeshRenderer>();
    return model;
}

void ShowHeldItems(vox::Scene& scene, float)
{
    for (auto [entity, held] : scene.Each<HeldItem>())
    {
        if (!entity.Has<HeldItemModels>()) entity.Add<HeldItemModels>();
        auto& models = entity.Get<HeldItemModels>().entities;

        const int count = held.item ? held.item->count : 0;
        while (static_cast<int>(models.size()) < count) models.push_back(CreateModel(scene, entity));

        for (int i = 0; i < static_cast<int>(models.size()); ++i)
        {
            models[i].SetActive(i < count);
            if (i >= count) continue;
            models[i].Get<vox::MeshRenderer>().mesh = scene.Get<ItemMeshes>().meshes.at(held.item->type);
            PlaceInHands(models[i].Get<vox::Transform>(), scene.Get<ItemTypes>().Get(held.item->type), i);
        }
    }
}
