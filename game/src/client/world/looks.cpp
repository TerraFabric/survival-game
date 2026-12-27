#include "looks.h"
#include "client/player/player_outfit.h"
#include "windmill.h"
#include "shared/components.h"
#include "shared/trees.h"
#include <engine/animation/animator.h>
#include <engine/scene/components.h>

// The model with the id of this item or building. Until it has one, the boxes from the data file.
template <typename Type>
static LoadedShape modelOf(const Type& type, const std::unordered_map<std::string, LoadedShape>& models) {
    if (auto model = models.find(type.id); model != models.end()) return model->second;
    std::vector<Vertex> vertices;
    for (const Box& box : type.shape) addBox(vertices, box.center, box.size, box.color);
    return {vertices, {{nullptr, 0, int(vertices.size())}}};
}

Looks::Looks() {
    // All made by the scripts in tools/blender.
    for (const auto& [name, shape] : loadShapes(assetPath("props/props.glb"))) props.try_emplace(name, shape);
    auto itemModels = loadShapes(assetPath("items/items.glb"));
    for (int i = 0; i < itemTypeCount(); ++i) items.emplace_back(modelOf(typeOf(ItemId(i)), itemModels));
    auto buildingModels = loadShapes(assetPath("buildings/buildings.glb"));
    for (int i = 0; i < buildingTypeCount(); ++i) buildings.emplace_back(modelOf(typeOf(BuildingId(i)), buildingModels));
}

const Mesh& Looks::meshOf(int propKind) const {
    switch (propKind) {
    case Prop::Windmill: return props.at("windmill");
    case Prop::Stump: return props.at("stump");
    case Prop::Bush: return props.at("bush");
    default: return props.at("dark_bush");
    }
}

void Looks::add(entt::registry& registry, entt::entity ownPlayer) {
    for (auto [entity, prop, transform] : registry.view<Prop, Transform>(entt::exclude<Model>).each()) {
        bool plant = prop.kind == Prop::Bush || prop.kind == Prop::DarkBush;
        registry.emplace<Model>(entity, &meshOf(prop.kind), !plant); // plants have no edge lines
        if (prop.kind == Prop::Windmill) addBehavior<Windmill>(registry, entity, props.at("windmill_wheel"));
    }
    for (auto [entity, someTree] : registry.view<Tree>(entt::exclude<Model>).each()) registry.emplace<Model>(entity, &props.at("tree"), false);
    for (auto [entity, building] : registry.view<Building>(entt::exclude<Model>).each()) {
        registry.remove<Preview>(entity); // it was a blueprint until now
        registry.emplace<Model>(entity, &meshOf(building.id));
    }
    // Blue, and stronger when all materials are there.
    for (auto [entity, blueprint] : registry.view<Blueprint>().each())
        registry.emplace_or_replace<Preview>(entity, &meshOf(blueprint.id), glm::vec4(0.45f, 0.70f, 0.95f, isComplete(blueprint) ? 0.75f : 0.45f));
    // Carried items get a shape too, but without a Transform they are not drawn.
    for (auto [entity, item] : registry.view<Item>(entt::exclude<Model>).each())
        registry.emplace<Model>(entity, &items[int(item.id)]);
    for (auto [entity, player] : registry.view<Player>(entt::exclude<Animator>).each()) {
        Animator& animator = registry.emplace<Animator>(entity, &survivor);
        animator.silhouette = entity == ownPlayer; // so we never lose sight of him
        animator.play("Idle");
        addBehavior<PlayerOutfit>(registry, entity);
    }
}
