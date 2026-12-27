#include "world_scene.h"
#include "shared/components.h"
#include "client/player/camera.h"
#include "shared/movement.h"
#include "shared/vault.h"
#include <engine/animation/animator.h>
#include <engine/physics/collider.h>
#include <engine/platform/input.h>
#include <engine/renderer/renderer.h>
#include <engine/scene/components.h>
#include <glm/gtc/matrix_transform.hpp>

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
    registry.emplace<Container>(hands, "Hands", noLimit, Size::Bulky, Icon::Hands, true);
    registry.get<Carrier>(player).containers.push_back(hands);

    entt::entity jeans = addItem(itemTypes.jeans, 1);
    registry.emplace<Container>(jeans, "Jeans", 1.0f, Size::Small, Icon::Jeans);
    registry.emplace<Wearable>(jeans, Slot::Legs);
    wear(registry, player, jeans);

    entt::entity backpack = addItem(itemTypes.backpack, 1);
    registry.emplace<Container>(backpack, "Backpack", 12.0f, Size::Medium, Icon::Backpack);
    registry.emplace<Wearable>(backpack, Slot::Back);
    wear(registry, player, backpack);
    putInside(registry, player, addItem(itemTypes.food, 2), backpack);

    // Something of everything to try it out, close to where the player starts.
    entt::entity box = add(crate, {-2.0f, 0, 1.0f}, 0.2f);
    registry.emplace<Collider>(box, Collider{.halfSize = {0.5f, 0.35f}});
    registry.emplace<Container>(box, "Crate", 60.0f, Size::Large, Icon::Crate);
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
    if (hud.update(input)) inventory.toggle();
    inventory.update(registry, player, input, mapSize, seconds); // after moving, to know what is close
    zoomCamera(registry, inventory.hasMouse() ? 0 : input.wheel(), seconds); // over a list, the wheel scrolls it
    pointer.update(registry, player, input, inventory, inventory.hasMouse() || hud.hasMouse()); // after the camera has moved
    animate(registry, seconds);
    spin(registry, seconds);
    blowWind(registry, seconds);
}

void WorldScene::render(Renderer& renderer) {
    Scene::render(renderer); // the camera, the sun and the entities
    renderer.drawGround(ground, mapSize, mapSize);
    hud.render(renderer.ui, inventory.isOpen(), burden(registry, player));
    pointer.render(renderer, registry);
    inventory.render(renderer.ui, registry, player);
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
