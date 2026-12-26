#include "world_scene.h"
#include "components.h"
#include "person.h"
#include <engine/platform/input.h>
#include <engine/renderer/renderer.h>
#include <engine/scene/components.h>

WorldScene::WorldScene() : person(makePerson()) {
    entt::entity player = registry.create();
    registry.emplace<Transform>(player);
    registry.emplace<Model>(player, &person);
    registry.emplace<Player>(player);

    entt::entity camera = registry.create();
    registry.emplace<Transform>(camera); // the point it looks at
    registry.emplace<Camera>(camera);

    entt::entity sun = registry.create();
    registry.emplace<Sun>(sun);
}

// A system: a function that goes through every entity with certain components.
static void movePlayer(entt::registry& registry, const Input& input, float seconds) {
    glm::vec3 direction(input.isDown(Key::D) - input.isDown(Key::A), 0,
                        input.isDown(Key::S) - input.isDown(Key::W));
    if (direction == glm::vec3(0)) return;
    direction = glm::normalize(direction); // or diagonals would be faster

    for (auto [entity, transform, player] : registry.view<Transform, Player>().each()) {
        transform.position += direction * player.speed * seconds;
        transform.angle = glm::atan(direction.x, direction.z); // face the way we walk
    }
}

static void followPlayer(entt::registry& registry) {
    for (auto [player, playerTransform, tag] : registry.view<Transform, Player>().each())
        for (auto [camera, cameraTransform, settings] : registry.view<Transform, Camera>().each())
            cameraTransform.position = playerTransform.position;
}

void WorldScene::update(const Input& input, float seconds) {
    movePlayer(registry, input, seconds);
    followPlayer(registry); // after moving, or the camera is a frame behind
}

void WorldScene::render(Renderer& renderer) {
    Scene::render(renderer); // the camera, the sun and the entities
    renderer.drawGround(grass, 64, 64);
}
