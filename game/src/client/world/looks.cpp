#include "looks.h"
#include "client/player/player_outfit.h"
#include "door_leaf.h"
#include "effects.h"
#include "person_look.h"
#include "windmill.h"
#include "shared/zombies.h"
#include <algorithm>
#include <engine/animation/animator.h>
#include <engine/files.h>
#include <engine/scene/components.h>
#include <filesystem>
#include <stdexcept>

// The model with this id. Until there is one, boxes.
static LoadedShape modelOf(const std::string& id, const std::vector<Box>& boxes, const std::unordered_map<std::string, LoadedShape>& models) {
    if (auto model = models.find(id); model != models.end()) return model->second;
    std::vector<Vertex> vertices;
    for (const Box& box : boxes) addBox(vertices, box.center, box.size, box.color);
    return {vertices, {{nullptr, 0, int(vertices.size())}}};
}

// An item with its own file, made by hand in Blender: all the objects in it together.
static LoadedShape loadItem(const std::string& path) {
    LoadedShape item;
    for (const auto& [name, part] : loadShapes(path)) {
        for (Surface surface : part.surfaces) {
            surface.firstVertex += int(item.vertices.size());
            item.surfaces.push_back(surface);
        }
        item.vertices.insert(item.vertices.end(), part.vertices.begin(), part.vertices.end());
    }
    return item;
}

Looks::Looks() {
    // All made in Blender, see tools/blender.
    for (const auto& [name, shape] : loadShapes(assetPath("props/props.glb"))) props.try_emplace(name, shape);
    auto itemModels = loadShapes(assetPath("items/items.glb"));
    const std::vector<Box> noModel{{{0, 0.1f, 0}, {0.2f, 0.2f, 0.2f}, {0.9f, 0.2f, 0.7f}}}; // pink, so nobody forgets to make one
    for (int i = 0; i < itemTypeCount(); ++i) {
        const std::string& id = typeOf(ItemId(i)).id;
        const std::string ownFile = assetPath("items/" + id + ".glb"); // goes before the one in items.glb
        items.emplace_back(std::filesystem::exists(ownFile) ? loadItem(ownFile) : modelOf(id, noModel, itemModels));
    }
    auto buildingModels = loadShapes(assetPath("buildings/buildings.glb"));
    for (int i = 0; i < buildingTypeCount(); ++i) buildings.emplace_back(modelOf(typeOf(BuildingId(i)).id, typeOf(BuildingId(i)).shape, buildingModels));
    for (int i = 0; i < buildingTypeCount(); ++i)
        if (const std::optional<Block>& door = typeOf(BuildingId(i)).door) // its model starts at the hinge
            leaves.try_emplace(i, modelOf(typeOf(BuildingId(i)).id + "_leaf", {{{door->size.x / 2, door->center.y, 0}, door->size, {0.5f, 0.36f, 0.23f}}}, buildingModels));
    for (int i = 0; i < buildingTypeCount(); ++i)
        if (const std::optional<Block>& pane = typeOf(BuildingId(i)).glass) {
            const std::string& id = typeOf(BuildingId(i)).id;
            const Box box{pane->center, pane->size, {0.62f, 0.76f, 0.82f}}, rest{pane->center - glm::vec3(0, 0.45f * pane->size.y, 0), pane->size * glm::vec3(1, 0.1f, 1), box.color};
            wholeGlass.try_emplace(i, modelOf(id + "_glass", {box}, buildingModels));
            brokenGlass.try_emplace(i, modelOf(id + "_broken", {rest}, buildingModels));
        }
}

const Mesh& Looks::meshOf(const std::string& prop) const {
    if (auto found = props.find(prop); found != props.end()) return found->second;
    throw std::runtime_error("There is no model \"" + prop + "\" in props.glb. A data file asks for it");
}

const Mesh& Looks::meshOf(Prop::Kind kind) const {
    switch (kind) {
    case Prop::Windmill: return props.at("windmill");
    case Prop::Stump: return props.at("stump");
    default: return props.at("dark_bush");
    }
}

void Looks::showGlass(entt::registry& registry, Particles& particles) {
    for (auto [entity, pane, building, model, transform] : registry.view<const Glass, const Building, Model, const Transform>().each()) {
        const Mesh& whole = wholeGlass.at(int(building.id));
        if (pane.broken && model.glass == &whole) glassBreaks(particles, transform, *typeOf(building.id).glass);
        model.glass = pane.broken ? &brokenGlass.at(int(building.id)) : &whole;
    }
}

void Looks::add(entt::registry& registry, entt::entity ownPlayer) {
    for (auto [entity, prop, transform] : registry.view<Prop, Transform>(entt::exclude<Model>).each()) {
        registry.emplace<Model>(entity, &meshOf(prop.kind), prop.kind != Prop::DarkBush); // plants have no edge lines
        if (prop.kind == Prop::Windmill) addBehavior<Windmill>(registry, entity, props.at("windmill_wheel"));
    }
    for (auto [entity, tree] : registry.view<Tree>(entt::exclude<Model>).each()) registry.emplace<Model>(entity, &meshOf(tree.id), false);
    for (auto [entity, plant] : registry.view<Plant>().each()) { // it changes when someone picks it, and when it is ripe again
        const PlantType& type = typeOf(plant.id);
        const Mesh& mesh = meshOf(plant.isRipe() ? type.ripeModel : type.pickedModel);
        const Model* now = registry.try_get<Model>(entity);
        if (!now || now->mesh != &mesh) registry.emplace_or_replace<Model>(entity, &mesh, false);
    }
    for (auto [entity, building] : registry.view<Building>(entt::exclude<Model>).each()) {
        registry.remove<Preview>(entity); // it was a blueprint until now
        const BuildingType& type = typeOf(building.id);
        registry.emplace<Model>(entity, &meshOf(building.id), !type.floor && !type.overhead); // or there would be a line between every two tiles
        if (type.door) addBehavior<DoorLeaf>(registry, entity, leaves.at(int(building.id)));
    }
    // Blue, and stronger when all materials are there.
    for (auto [entity, blueprint] : registry.view<Blueprint>().each())
        registry.emplace_or_replace<Preview>(entity, &meshOf(blueprint.id), glm::vec4(0.45f, 0.70f, 0.95f, isComplete(blueprint) ? 0.75f : 0.45f));
    // Carried items get a shape too, but without a Transform they are not drawn.
    for (auto [entity, item] : registry.view<Item>(entt::exclude<Model>).each())
        registry.emplace<Model>(entity, &items[int(item.id)]);
    // The clothes among some things, one for each place.
    auto clothesIn = [&](const std::vector<entt::entity>& things, std::vector<Slot> shown) {
        std::vector<WornPiece> clothes;
        for (entt::entity item : things) {
            const Wearable* wearable = registry.try_get<Wearable>(item);
            if (!wearable || !registry.all_of<Item>(item) || std::find(shown.begin(), shown.end(), wearable->slot) != shown.end()) continue;
            shown.push_back(wearable->slot);
            clothes.push_back(wornPiece(registry, item));
        }
        return clothes;
    };
    for (auto [entity, zombie, look, belongings] : registry.view<Zombie, Appearance, Belongings>().each()) // animateZombies does the rest
        registry.get_or_emplace<Animator>(entity, &survivor).parts = personParts(survivor, look, clothesIn(belongings.items, {}), true);
    for (auto [entity, look, container] : registry.view<Corpse, Appearance, Container>().each()) {
        if (!registry.all_of<Animator>(entity)) registry.emplace<Animator>(entity, &survivor).play("Sleep"); // on his back
        // Without a backpack, which would go through the ground.
        registry.get<Animator>(entity).parts = personParts(survivor, look, clothesIn(container.items, {Slot::Back}), registry.all_of<Zombie>(entity));
    }
    for (auto [entity, player] : registry.view<Player>(entt::exclude<Animator>).each()) {
        Animator& animator = registry.emplace<Animator>(entity, &survivor);
        animator.silhouette = entity == ownPlayer; // so we never lose sight of him
        animator.play("Idle");
        addBehavior<PlayerOutfit>(registry, entity);
    }
}
