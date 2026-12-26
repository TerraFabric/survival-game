#include "world_scene.h"
#include "components.h"
#include <engine/platform/input.h>
#include <engine/renderer/renderer.h>
#include <engine/scene/components.h>

WorldScene::WorldScene() {
    entt::entity player = add(person, {0, 0, 0});
    registry.emplace<Player>(player);

    entt::entity camera = registry.create();
    registry.emplace<Transform>(camera); // the point it looks at
    registry.emplace<Camera>(camera);

    entt::entity sun = registry.create();
    registry.emplace<Sun>(sun);

    entt::entity fog = registry.create();
    registry.emplace<Fog>(fog);

    entt::entity field = add(grass, {0, 0, 0});
    registry.get<Model>(field).edgeLines = false;
    registry.get<Model>(field).castsShadow = false; // thousands of tiny shadows would only be noise

    add(windmill, {-4.5f, 0, -3.0f}, 0.35f);

    // Along the front of the path, with a gap to walk through.
    add(fence, {4.0f, 0, 8.0f}, 0.15f);
    add(fence, {7.9f, 0, 7.4f}, 0.15f);
    add(fence, {-7.0f, 0, 12.0f}, 0.45f);

    addPlant(tree, {-11.5f, 0, -4.5f});
    addPlant(tree, {9.0f, 0, -7.5f}, 2.0f);
    addPlant(tree, {12.5f, 0, -3.5f}, 4.0f);

    addPlant(bush, {-7.8f, 0, 3.0f});
    addPlant(bush, {0.5f, 0, 7.0f}, 1.5f);
    addPlant(bush, {5.5f, 0, -5.0f}, 3.0f);
    addPlant(bush, {-1.0f, 0, -8.0f}, 4.0f);

    // Dark ones close to the camera frame the picture.
    addPlant(darkBush, {10.5f, 0, 9.5f});
    addPlant(darkBush, {12.0f, 0, 11.0f}, 2.0f);
    addPlant(darkBush, {-3.0f, 0, 12.5f}, 1.0f);
    addPlant(darkBush, {-6.5f, 0, -3.6f}, 2.5f);
}

entt::entity WorldScene::add(const Mesh& mesh, glm::vec3 position, float angle) {
    entt::entity entity = registry.create();
    registry.emplace<Transform>(entity, position, angle);
    registry.emplace<Model>(entity, &mesh);
    return entity;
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
    renderer.drawGround(ground, 64, 64);
}

void WorldScene::addPlant(const Mesh& mesh, glm::vec3 position, float angle) {
    entt::entity plant = add(mesh, position, angle);
    registry.get<Model>(plant).edgeLines = false;
}
