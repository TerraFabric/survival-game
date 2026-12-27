#include "looks.h"
#include "windmill.h"
#include "shared/components.h"
#include "shared/trees.h"
#include <engine/animation/animator.h>
#include <engine/scene/components.h>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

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
    }
    dress(registry);
}

// From the space of an item that lies on the ground to that of the character, as he was modeled.
static glm::mat4 inHand(const AnimatedModel& model, int hand, const ItemType& item) {
    glm::mat4 space = model.boneSpace(hand);
    glm::vec3 along = glm::normalize(glm::vec3(space[1])); // a bone points along its own y, here to the fingers
    glm::vec3 palm = glm::vec3(space[3]) + along * 0.085f;
    // Long things point to the side of the thumb, which is the front, and a blade points where the fingers do.
    glm::vec3 front = glm::normalize(glm::vec3(0, 0, 1) - along * along.z);
    glm::mat4 place(glm::vec4(front, 0), glm::vec4(glm::cross(along, front), 0), glm::vec4(along, 0), glm::vec4(palm, 1));
    place = glm::scale(place, glm::vec3(1 / model.scale)); // the character is drawn larger than he is, and the item is not
    return glm::translate(place, -glm::vec3(item.grip, item.shape[0].center.y, 0));
}

static glm::mat4 onShoulder(const AnimatedModel& model) {
    glm::mat4 place = glm::translate(glm::mat4(1), glm::vec3(-0.27f, 1.53f, 0));  // the right one
    place = glm::rotate(place, -glm::half_pi<float>(), glm::vec3(0, 1, 0)); // long things from the back to the front
    return glm::scale(place, glm::vec3(1 / model.scale));
}

void Looks::dress(entt::registry& registry) {
    registry.clear<Attached>();
    const int hand = survivor.bone("Hand.R"), chest = survivor.bone("Chest");

    for (auto [player, carrier, animator] : registry.view<Carrier, Animator>().each()) {
        // The parts of the model have the ids of the items.
        animator.parts = {survivor.part("body")};
        entt::entity held = entt::null, carried = entt::null;
        for (entt::entity container : carrier.containers) {
            if (const Item* worn = registry.try_get<Item>(container)) {
                if (const ModelPart* part = survivor.part(worn->type().id)) animator.parts.push_back(part);
                continue;
            }
            for (entt::entity entity : registry.get<Container>(container).items) { // the hands
                const ItemType& type = registry.get<Item>(entity).type();
                if (type.size == Size::Bulky) carried = entity;
                else if (held == entt::null || (type.grip != 0 && registry.get<Item>(held).type().grip == 0)) held = entity; // rather a tool
            }
        }
        if (held != entt::null) registry.emplace<Attached>(held, player, hand, inHand(survivor, hand, registry.get<Item>(held).type()));
        if (carried != entt::null) registry.emplace<Attached>(carried, player, chest, onShoulder(survivor));
    }
}
