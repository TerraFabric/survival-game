#include "looks.h"
#include "props.h"
#include "shared/components.h"
#include "shared/trees.h"
#include <engine/animation/animator.h>
#include <engine/scene/components.h>
#include <glm/gtc/matrix_transform.hpp>

Looks::Looks()
    : windmill(makeWindmill()), wheel(makeWindmillWheel()), tree(makeTree({0.27f, 0.42f, 0.30f})), stump(makeStump()),
      bush(makeBush({0.36f, 0.50f, 0.27f})), darkBush(makeBush({0.17f, 0.29f, 0.28f})) {
    for (int i = 0; i < itemTypeCount(); ++i) items.emplace_back(makeShape(typeOf(ItemId(i)).shape));
    for (int i = 0; i < buildingTypeCount(); ++i) buildings.emplace_back(makeShape(typeOf(BuildingId(i)).shape));
}

const Mesh& Looks::meshOf(int propKind) const {
    switch (propKind) {
    case Prop::Windmill: return windmill;
    case Prop::Stump: return stump;
    case Prop::Bush: return bush;
    default: return darkBush;
    }
}

void Looks::add(entt::registry& registry, entt::entity ownPlayer) {
    for (auto [entity, prop, transform] : registry.view<Prop, Transform>(entt::exclude<Model>).each()) {
        bool plant = prop.kind == Prop::Bush || prop.kind == Prop::DarkBush;
        registry.emplace<Model>(entity, &meshOf(prop.kind), !plant); // plants have no edge lines

        if (prop.kind == Prop::Windmill) {
            float angle = transform.angles.y; // the tower is turned, so the hub is too
            glm::mat4 turn = glm::rotate(glm::mat4(1), angle, glm::vec3(0, 1, 0));
            glm::vec3 hub = transform.position + glm::vec3(turn * glm::vec4(windmillHub, 1));
            entt::entity turning = registry.create(); // only here to be seen, the rules don't know it
            registry.emplace<Transform>(turning, hub, glm::vec3(0, angle, 0));
            registry.emplace<Model>(turning, &wheel);
            registry.emplace<Spin>(turning, 0.8f);
        }
    }
    for (auto [entity, someTree] : registry.view<Tree>(entt::exclude<Model>).each()) registry.emplace<Model>(entity, &tree, false);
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
        Animator& animator = registry.emplace<Animator>(entity, &matt);
        animator.silhouette = entity == ownPlayer; // so we never lose sight of him
        animator.play("Idle");
    }
}
