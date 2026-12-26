#include "world_scene.h"
#include "components.h"
#include <engine/platform/input.h>
#include <engine/scene/components.h>

WorldScene::WorldScene() {
    entt::entity player = registry.create();
    registry.emplace<Transform>(player, 232.0f, 123.0f);
    registry.emplace<Sprite>(player, &zombie);
    registry.emplace<Player>(player);
}

// A system: a function that goes through every entity with certain components.
static void movePlayer(entt::registry& registry, const Input& input, float seconds) {
    float dx = float(input.isDown(Key::D) - input.isDown(Key::A));
    float dy = float(input.isDown(Key::S) - input.isDown(Key::W));
    if (dx != 0 && dy != 0) dx *= 0.707f, dy *= 0.707f; // or diagonals would be faster

    for (auto [entity, transform, player] : registry.view<Transform, Player>().each()) {
        transform.x += dx * player.speed * seconds;
        transform.y += dy * player.speed * seconds;
    }
}

void WorldScene::update(const Input& input, float seconds) {
    movePlayer(registry, input, seconds);
}
