#include "world_scene.h"
#include "components.h"
#include <engine/platform/input.h>
#include <engine/renderer/renderer.h>
#include <engine/scene/components.h>

WorldScene::WorldScene() {
    entt::entity player = registry.create();
    registry.emplace<Transform>(player);
    registry.emplace<Sprite>(player, &zombie);
    registry.emplace<Player>(player);
}

// A system: a function that goes through every entity with certain components.
static void movePlayer(entt::registry& registry, const Input& input, float seconds) {
    glm::vec3 direction(input.isDown(Key::D) - input.isDown(Key::A), 0,
                        input.isDown(Key::S) - input.isDown(Key::W));
    if (direction == glm::vec3(0)) return;
    direction = glm::normalize(direction); // or diagonals would be faster

    for (auto [entity, transform, player] : registry.view<Transform, Player>().each())
        transform.position += direction * player.speed * seconds;
}

static void followPlayer(entt::registry& registry, Camera& camera) {
    for (auto [entity, transform, player] : registry.view<Transform, Player>().each())
        camera.target = transform.position;
}

void WorldScene::update(const Input& input, float seconds) {
    movePlayer(registry, input, seconds);
    followPlayer(registry, camera); // after moving, or the camera is a frame behind
}

void WorldScene::render(Renderer& renderer) {
    renderer.drawGround(grass, 64, 64);
    Scene::render(renderer); // the entities
}
