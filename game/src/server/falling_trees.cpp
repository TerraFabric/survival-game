#include "falling_trees.h"
#include "shared/components.h"
#include "shared/items.h"
#include "shared/placing.h"
#include "shared/trees.h"
#include <engine/physics/collider.h>
#include <engine/scene/components.h>
#include <glm/gtc/constants.hpp>

// On a tree that is falling, to know when it lies on the ground.
struct Falling {
    float time = 0; // seconds
};

void letFall(entt::registry& registry, entt::entity tree) {
    registry.get<Tree>(tree).falling = true;
    registry.remove<Collider>(tree);
    registry.emplace<Falling>(tree);
}

void startFalling(entt::registry& registry, entt::entity tree) {
    letFall(registry, tree);
    entt::entity stump = registry.create(); // without a Collider, so it is in nobody's way
    registry.emplace<Prop>(stump, Prop::Stump);
    registry.emplace<Transform>(stump, Transform(registry.get<Transform>(tree)));
}

bool moveFallingTrees(entt::registry& registry) {
    bool changed = false;
    for (auto [entity, tree, falling, transform] : registry.view<Tree, Falling, Transform>().each()) {
        falling.time += tickSeconds;
        if (falling.time < fallSeconds) continue;

        // What it leaves lies one after the other, along the trunk.
        glm::vec3 direction(glm::sin(tree.direction), 0, glm::cos(tree.direction));
        glm::vec3 place = transform.position;
        const float edge = mapSize / 2 - 0.5f;
        for (const Work::Part& part : typeOf(tree.id).drops)
            for (int i = 0; i < part.count; ++i) {
                place += direction * (i == 0 ? 1.1f : 1.6f);
                glm::vec3 inside(glm::clamp(place.x, -edge, edge), 0, glm::clamp(place.z, -edge, edge));
                putOnGround(registry, addItem(registry, part.item, 1), inside, tree.direction - glm::half_pi<float>()); // a log is long in x
            }
        registry.destroy(entity);
        changed = true;
    }
    return changed;
}
