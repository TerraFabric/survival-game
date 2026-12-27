#include "world_scene.h"
#include "server/map.h"
#include "shared/components.h"
#include "client/player/camera.h"
#include "shared/movement.h"
#include "shared/vault.h"
#include <engine/animation/animator.h>
#include <engine/physics/collider.h>
#include <engine/platform/input.h>
#include <engine/renderer/renderer.h>
#include <engine/scene/components.h>

// Someone to play, with what he wears.
static entt::entity addPlayer(entt::registry& registry) {
    entt::entity player = registry.create();
    registry.emplace<Transform>(player);
    registry.emplace<Player>(player);
    registry.emplace<Collider>(player, Collider{.radius = 0.3f, .moves = true});

    const float noLimit = 1000;
    entt::entity hands = registry.create();
    registry.emplace<Container>(hands, "Hands", noLimit, Size::Bulky, true);
    registry.emplace<Carrier>(player).containers.push_back(hands);

    entt::entity jeans = addItem(registry, ItemId::Jeans, 1);
    registry.emplace<Container>(jeans, "Jeans", 1.0f, Size::Small);
    registry.emplace<Wearable>(jeans, Slot::Legs);
    wear(registry, player, jeans);

    entt::entity backpack = addItem(registry, ItemId::Backpack, 1);
    registry.emplace<Container>(backpack, "Backpack", 12.0f, Size::Medium).items = {addItem(registry, ItemId::Food, 2)};
    registry.emplace<Wearable>(backpack, Slot::Back);
    wear(registry, player, backpack);
    return player;
}

WorldScene::WorldScene() {
    buildMap(registry);
    player = addPlayer(registry);
    looks.add(registry);

    entt::entity camera = registry.create();
    registry.emplace<Transform>(camera); // the point it looks at
    registry.emplace<Camera>(camera).mapSize = {mapSize, mapSize};

    registry.emplace<Sun>(registry.create());
    registry.emplace<Fog>(registry.create());
    registry.emplace<Wind>(registry.create());

    entt::entity field = registry.create();
    registry.emplace<Transform>(field);
    // No edge lines. Thousands of tiny shadows would only be noise. The feet in it are no silhouette.
    registry.emplace<Model>(field, &grass, false, false, false);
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
    looks.add(registry); // splitting a stack makes a new item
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
