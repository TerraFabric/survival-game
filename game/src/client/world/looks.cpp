#include "looks.h"
#include "props.h"
#include "shared/components.h"
#include <engine/animation/animator.h>
#include <engine/scene/components.h>
#include <glm/gtc/matrix_transform.hpp>

Looks::Looks()
    : windmill(makeWindmill()), wheel(makeWindmillWheel()), fence(makeFence()), tree(makeTree({0.27f, 0.42f, 0.30f})),
      bush(makeBush({0.36f, 0.50f, 0.27f})), darkBush(makeBush({0.17f, 0.29f, 0.28f})), crate(makeCrate()) {
    for (int i = 0; i < itemTypeCount(); ++i) items.emplace_back(makeShape(typeOf(ItemId(i)).shape));
    for (int i = 0; i < stationTypeCount(); ++i) stations.emplace_back(makeShape(typeOf(StationId(i)).shape));
}

const Mesh& Looks::meshOf(int propKind) const {
    switch (propKind) {
    case Prop::Windmill: return windmill;
    case Prop::Fence: return fence;
    case Prop::Tree: return tree;
    case Prop::Bush: return bush;
    case Prop::DarkBush: return darkBush;
    default: return crate;
    }
}

void Looks::add(entt::registry& registry, entt::entity ownPlayer) {
    for (auto [entity, prop, transform] : registry.view<Prop, Transform>(entt::exclude<Model>).each()) {
        bool plant = prop.kind == Prop::Tree || prop.kind == Prop::Bush || prop.kind == Prop::DarkBush;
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
    for (auto [entity, station] : registry.view<Station>(entt::exclude<Model>).each())
        registry.emplace<Model>(entity, &stations[int(station.id)]);
    // Carried items get a shape too, but without a Transform they are not drawn.
    for (auto [entity, item] : registry.view<Item>(entt::exclude<Model>).each())
        registry.emplace<Model>(entity, &items[int(item.id)]);
    for (auto [entity, player] : registry.view<Player>(entt::exclude<Animator>).each()) {
        Animator& animator = registry.emplace<Animator>(entity, &matt);
        animator.silhouette = entity == ownPlayer; // so we never lose sight of him
        animator.play("Idle");
    }
}
