#include "world_scene.h"
#include "client/player/animation.h"
#include "client/player/camera.h"
#include <engine/animation/animator.h>
#include <engine/platform/input.h>
#include <engine/renderer/renderer.h>
#include <engine/scene/components.h>

WorldScene::WorldScene() {
    player = server.addPlayer();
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

// Runs as many ticks as fit in the time that passed: none in most frames, and sometimes two after a slow one.
// What is left over says how far we are on the way to the next tick, and things are drawn that far between the last two.
void WorldScene::runTicks(float seconds) {
    waiting += seconds;
    while (waiting >= tickSeconds) {
        for (auto [entity, transform, someone] : registry.view<Transform, Player>().each())
            registry.emplace_or_replace<Previous>(entity, transform.position);
        server.tick();
        waiting -= tickSeconds;
    }
    blend = waiting / tickSeconds;
}

void WorldScene::update(const Input& input, float seconds) {
    // 1. Tell the server what we want, and let it run.
    Controls controls;
    controls.walk = {input.isDown(Key::D) - input.isDown(Key::A), input.isDown(Key::S) - input.isDown(Key::W)};
    controls.run = input.isDown(Key::Shift);
    controls.vault = input.wasPressed(Key::Space);
    server.setControls(player, controls);
    runTicks(seconds);

    // 2. Everything else is only for this screen, so it happens every frame.
    looks.add(registry); // a tick can make new items, such as when a stack is split
    followPlayer(registry, shownPosition(player)); // after moving, or the camera is a frame behind
    if (hud.update(input)) inventory.toggle();
    if (auto action = inventory.update(registry, player, input, seconds)) server.ask(player, *action);
    zoomCamera(registry, inventory.hasMouse() ? 0 : input.wheel(), seconds); // over a list, the wheel scrolls it
    pointer.update(registry, player, input, inventory, inventory.hasMouse() || hud.hasMouse()); // after the camera has moved
    animatePlayers(registry, blend);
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
