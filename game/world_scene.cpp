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
    player = registry.create();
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

    addThingsToCarry();
}

entt::entity WorldScene::addItem(const ItemType& type, int count) {
    entt::entity item = registry.create();
    registry.emplace<Item>(item, &type, count);
    return item;
}

void WorldScene::addThingsToCarry() {
    const float noLimit = 1000;
    registry.emplace<Carrier>(player);
    entt::entity hands = registry.create();
    registry.emplace<Container>(hands, "Hands", noLimit, Size::Bulky, true);
    registry.get<Carrier>(player).containers.push_back(hands);

    entt::entity jeans = addItem(itemTypes.jeans, 1);
    registry.emplace<Container>(jeans, "Jeans", 1.0f, Size::Small);
    registry.emplace<Wearable>(jeans, Slot::Legs);
    wear(registry, player, jeans);

    entt::entity backpack = addItem(itemTypes.backpack, 1);
    registry.emplace<Container>(backpack, "Backpack", 12.0f, Size::Medium);
    registry.emplace<Wearable>(backpack, Slot::Back);
    wear(registry, player, backpack);
    putInside(registry, player, addItem(itemTypes.food, 2), backpack);

    // Something of everything to try it out, close to where the player starts.
    entt::entity box = add(crate, {-2.0f, 0, 1.0f}, 0.2f);
    registry.emplace<Collider>(box, Collider{.halfSize = {0.5f, 0.35f}});
    registry.emplace<Container>(box, "Crate", 60.0f, Size::Large);
    putInside(registry, player, addItem(itemTypes.hammer, 1), box);
    putInside(registry, player, addItem(itemTypes.nails, 150), box);
    putInside(registry, player, addItem(itemTypes.food, 4), box);

    putOnGround(registry, addItem(itemTypes.log, 1), {1.6f, 0, 1.6f}, 0.3f);
    putOnGround(registry, addItem(itemTypes.log, 1), {1.9f, 0, 2.1f}, 0.2f);
    putOnGround(registry, addItem(itemTypes.plank, 6), {2.2f, 0, 0.6f}, -0.2f);
    putOnGround(registry, addItem(itemTypes.nails, 50), {0.6f, 0, 1.3f});
    putOnGround(registry, addItem(itemTypes.axe, 1), {-0.6f, 0, 1.8f}, 0.5f);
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

    for (auto [entity, transform, animator, player] : registry.view<Transform, Animator, Player>(entt::exclude<Vault>).each()) {
        if (moving) {
            float load = burden(registry, entity); // 0 to 1
            bool running = input.isDown(Key::Shift) && load == 0;
            float speed = running ? player.runSpeed : player.walkSpeed * glm::mix(1.0f, 0.5f, load);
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

static glm::vec3 clampToMap(glm::vec3 position, float mapSize) {
    const float side = 0.5f;
    const float back = 3.5f; // more here, because his head is higher on the screen than his feet
    position.x = std::clamp(position.x, -mapSize / 2 + side, mapSize / 2 - side);
    position.z = std::clamp(position.z, -mapSize / 2 + back, mapSize / 2 - side);
    return position;
}

// With Space, close to something Vaultable and facing it, the player starts to jump over it.
static void startVault(entt::registry& registry, const Input& input, float mapSize) {
    const float reach = 0.4f; // units between the player and the obstacle
    if (!input.wasPressed(Key::Space)) return;

    for (auto [entity, transform, animator, collider, player] :
         registry.view<Transform, Animator, Collider, Player>(entt::exclude<Vault>).each())
        for (auto [obstacle, place, box] : registry.view<Transform, Collider, Vaultable>().each()) {
            // Two directions on the ground: along the obstacle, and straight across it.
            float angle = place.angles.y;
            glm::vec3 along(glm::cos(angle), 0, -glm::sin(angle));
            glm::vec3 across(glm::sin(angle), 0, glm::cos(angle));

            glm::vec3 offset = transform.position - place.position;
            if (glm::abs(glm::dot(offset, along)) > box.halfSize.x) continue; // next to its end
            float distance = glm::dot(offset, across); // negative when we are behind it
            if (distance > 0) across = -across;        // now it points from us to the other side
            distance = glm::abs(distance);

            float touching = box.halfSize.y + collider.radius;
            if (distance > touching + reach) continue;
            glm::vec3 facing(glm::sin(transform.angles.y), 0, glm::cos(transform.angles.y));
            if (glm::dot(facing, across) < 0.5f) continue; // more than 60 degrees away from it

            // Land as far behind it as we are in front of it now, if there is room.
            glm::vec3 to = transform.position + across * (distance + glm::max(distance, touching + 0.1f));
            if (!isFree(registry, entity, to) || clampToMap(to, mapSize) != to) continue;

            registry.emplace<Vault>(entity, transform.position, to);
            collider.moves = false; // or collide() would push him back out of the fence
            transform.angles.y = glm::atan(across.x, across.z);
            animator.play("Jump", 1, 0.1f);
            break;
        }
}

static void vault(entt::registry& registry, float seconds) {
    // Jump goes from standing to the highest point, and Jump_Land from there to standing. Both take a third
    // of a second. He is only off the ground in the middle, so that is when he moves.
    const float highest = 0.33f, end = 0.66f;
    const float leaves = 0.16f, lands = 0.50f;

    for (auto [entity, transform, animator, collider, vault] : registry.view<Transform, Animator, Collider, Vault>().each()) {
        vault.time += seconds;
        if (vault.time >= highest) animator.play("Jump_Land", 1, 0.1f);

        float amount = glm::clamp((vault.time - leaves) / (lands - leaves), 0.0f, 1.0f);
        transform.position = glm::mix(vault.from, vault.to, amount);
        transform.position.y = 0.25f * 4 * amount * (1 - amount); // the clip lifts him too, this is a bit extra

        if (vault.time >= end) {
            collider.moves = true;
            registry.remove<Vault>(entity); // last, because it deletes vault. Now movePlayer takes over again
        }
    }
}

// The camera stops at the edge of the map, so the player has to stop too, or he walks out of the picture.
static void keepPlayerOnMap(entt::registry& registry, float mapSize) {
    for (auto [entity, transform, player] : registry.view<Transform, Player>().each())
        transform.position = clampToMap(transform.position, mapSize);
}

static void followPlayer(entt::registry& registry) {
    for (auto [player, playerTransform, tag] : registry.view<Transform, Player>().each())
        for (auto [camera, cameraTransform, settings] : registry.view<Transform, Camera>().each())
            cameraTransform.position = playerTransform.position * glm::vec3(1, 0, 1); // it stays level when he jumps
}

static void zoomCamera(entt::registry& registry, int steps, float seconds) {
    const int furthest = -1, closest = 3;
    for (auto [entity, camera] : registry.view<Camera>().each()) {
        camera.zoomTarget = std::clamp(camera.zoomTarget + steps, furthest, closest);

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
    startVault(registry, input, mapSize);
    movePlayer(registry, input, seconds);
    vault(registry, seconds);
    collide(registry);
    keepPlayerOnMap(registry, mapSize);
    followPlayer(registry); // after moving, or the camera is a frame behind
    inventory.update(registry, player, input, mapSize, seconds); // after moving, to know what is close
    zoomCamera(registry, inventory.isOpen() ? 0 : input.wheel(), seconds); // when open, the wheel scrolls the lists
    animate(registry, seconds);
    spin(registry, seconds);
    blowWind(registry, seconds);
}

void WorldScene::render(Renderer& renderer) {
    Scene::render(renderer); // the camera, the sun and the entities
    renderer.drawGround(ground, mapSize, mapSize);
    inventory.render(renderer, registry, player);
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
    registry.emplace<Vaultable>(entity);
}
