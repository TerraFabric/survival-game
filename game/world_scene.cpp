#include "world_scene.h"
#include "components.h"
#include <engine/animation/animator.h>
#include <engine/physics/collider.h>
#include <engine/platform/input.h>
#include <engine/renderer/renderer.h>
#include <engine/scene/components.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>

WorldScene::WorldScene() {
    entt::entity player = registry.create();
    registry.emplace<Transform>(player);
    Animator& animator = registry.emplace<Animator>(player, &matt);
    animator.silhouette = true; // so we never lose sight of the player
    animator.play("Idle");
    registry.emplace<Player>(player);
    registry.emplace<Collider>(player, Collider{.radius = 0.3f, .moves = true});

    entt::entity camera = registry.create();
    registry.emplace<Transform>(camera); // the point it looks at
    registry.emplace<Camera>(camera).mapSize = {mapSize, mapSize};

    entt::entity sun = registry.create();
    registry.emplace<Sun>(sun);

    entt::entity fog = registry.create();
    registry.emplace<Fog>(fog);

    entt::entity wind = registry.create();
    registry.emplace<Wind>(wind);

    entt::entity field = add(grass, {0, 0, 0});
    registry.get<Model>(field).edgeLines = false;
    registry.get<Model>(field).castsShadow = false; // thousands of tiny shadows would only be noise
    registry.get<Model>(field).hidesCharacters = false;

    glm::vec3 place(-4.5f, 0, -3.0f);
    float angle = 0.35f;
    entt::entity tower = add(windmill, place, angle);
    registry.emplace<Collider>(tower, Collider{.halfSize = {1.35f, 1.35f}});
    glm::mat4 turn = glm::rotate(glm::mat4(1), angle, glm::vec3(0, 1, 0)); // the tower is turned, so the hub is too
    entt::entity mill = add(wheel, place + glm::vec3(turn * glm::vec4(windmillHub, 1)), angle);
    registry.emplace<Spin>(mill, 0.8f);

    // Along the front of the path, with a gap to walk through.
    addFence( {4.0f, 0, 8.0f}, 0.15f);
    addFence( {7.9f, 0, 7.4f}, 0.15f);
    addFence( {-7.0f, 0, 12.0f}, 0.45f);

    addTree( {-11.5f, 0, -4.5f});
    addTree( {9.0f, 0, -7.5f}, 2.0f);
    addTree( {12.5f, 0, -3.5f}, 4.0f);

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
    registry.emplace<Transform>(entity, position, glm::vec3(0, angle, 0));
    registry.emplace<Model>(entity, &mesh);
    return entity;
}

// A system: a function that goes through every entity with certain components.
static void movePlayer(entt::registry& registry, const Input& input, float seconds) {
    glm::vec3 direction(input.isDown(Key::D) - input.isDown(Key::A), 0,
                        input.isDown(Key::S) - input.isDown(Key::W));
    bool moving = direction != glm::vec3(0);
    if (moving) direction = glm::normalize(direction); // or diagonals would be faster
    bool running = input.isDown(Key::Shift);

    for (auto [entity, transform, animator, player] : registry.view<Transform, Animator, Player>().each()) {
        if (moving) {
            float speed = running ? player.runSpeed : player.walkSpeed;
            transform.position += direction * speed * seconds;
            transform.angles.y = glm::atan(direction.x, direction.z); // face the way we walk
            // Match the clip to the speed, so the feet slide less over the ground.
            if (running) animator.play("Run", speed / player.runClipSpeed);
            else animator.play("Walk", speed / player.walkClipSpeed);
        } else {
            animator.play("Idle");
        }
    }
}

// The camera stops at the edge of the map, so the player has to stop too, or he walks out of the picture.
static void keepPlayerOnMap(entt::registry& registry, float mapSize) {
    const float side = 0.5f;
    const float back = 3.5f; // more here, because his head is higher on the screen than his feet
    for (auto [entity, transform, player] : registry.view<Transform, Player>().each()) {
        transform.position.x = std::clamp(transform.position.x, -mapSize / 2 + side, mapSize / 2 - side);
        transform.position.z = std::clamp(transform.position.z, -mapSize / 2 + back, mapSize / 2 - side);
    }
}

static void followPlayer(entt::registry& registry) {
    for (auto [player, playerTransform, tag] : registry.view<Transform, Player>().each())
        for (auto [camera, cameraTransform, settings] : registry.view<Transform, Camera>().each())
            cameraTransform.position = playerTransform.position;
}

static void zoomCamera(entt::registry& registry, const Input& input, float seconds) {
    const int furthest = -1, closest = 3;
    for (auto [entity, camera] : registry.view<Camera>().each()) {
        camera.zoomTarget = std::clamp(camera.zoomTarget + input.wheel(), furthest, closest);

        // Go a part of the way that is left, so it starts fast and slows down at the end.
        float left = camera.zoomTarget - camera.zoom;
        camera.zoom += left * (1 - glm::exp(-15 * seconds)); // the same on slow and fast computers
        if (glm::abs(left) < 0.002f) camera.zoom = float(camera.zoomTarget); // or it would never quite arrive
    }
}

// The simplest animation: change a value a little every frame. Multiplying by the seconds since
// the last frame makes it turn at the same speed on a slow and a fast computer.
static void spin(entt::registry& registry, float seconds) {
    for (auto [entity, transform, spin] : registry.view<Transform, Spin>().each())
        transform.angles.z += spin.speed * seconds;
}

static void blowWind(entt::registry& registry, float seconds) {
    for (auto [entity, wind] : registry.view<Wind>().each())
        wind.time += seconds; // the vertex shader does the rest
}

void WorldScene::update(const Input& input, float seconds) {
    movePlayer(registry, input, seconds);
    collide(registry);
    keepPlayerOnMap(registry, mapSize);
    followPlayer(registry); // after moving, or the camera is a frame behind
    zoomCamera(registry, input, seconds);
    animate(registry, seconds);
    spin(registry, seconds);
    blowWind(registry, seconds);
}

void WorldScene::render(Renderer& renderer) {
    Scene::render(renderer); // the camera, the sun and the entities
    renderer.drawGround(ground, mapSize, mapSize);
}

entt::entity WorldScene::addPlant(const Mesh& mesh, glm::vec3 position, float angle) {
    entt::entity plant = add(mesh, position, angle);
    registry.get<Model>(plant).edgeLines = false;
    return plant;
}

void WorldScene::addTree(glm::vec3 position, float angle) {
    entt::entity entity = addPlant(tree, position, angle);
    registry.emplace<Collider>(entity, Collider{.radius = 0.25f}); // only the trunk, so you can walk under the leaves
}

void WorldScene::addFence(glm::vec3 position, float angle) {
    entt::entity entity = add(fence, position, angle);
    registry.emplace<Collider>(entity, Collider{.halfSize = {2.0f, 0.12f}});
}
