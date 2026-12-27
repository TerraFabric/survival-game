#include "world_pointer.h"
#include "inventory_screen.h"
#include "client/building/site_screen.h"
#include "client/crafting/craft_screen.h"
#include "shared/items.h"
#include "shared/building.h"
#include "client/ui/style.h"
#include "client/world/mouse_ray.h"
#include <engine/platform/input.h>
#include <engine/renderer/renderer.h>
#include <engine/scene/components.h>
#include <limits>

// Blueprints look different, so they have no Model.
static const Mesh* meshOf(const entt::registry& registry, entt::entity entity) {
    if (const Model* model = registry.try_get<Model>(entity)) return model->mesh;
    const Preview* preview = registry.try_get<Preview>(entity);
    return preview ? preview->mesh : nullptr;
}

static entt::entity findUnderMouse(const entt::registry& registry, const Input& input) {
    MouseRay ray = mouseRay(registry, input);
    entt::entity found = entt::null;
    float closest = -std::numeric_limits<float>::infinity();
    auto compare = [&](entt::entity entity, float distance) {
        if (distance <= closest) return;
        closest = distance;
        found = entity;
    };
    glm::vec3 extra(2 * ray.pixel); // around it, or nails would be hard to hit
    for (auto [entity, transform, item, model] : registry.view<const Transform, const Item, const Model>().each())
        compare(entity, hitBox(ray, transform, model.mesh->low - extra, model.mesh->high + extra));
    // Each box of these on its own, so we can point at what is in a shelf or behind a fence.
    for (auto [entity, transform, building] : registry.view<const Transform, const Building>().each())
        compare(entity, hitBuilding(ray, transform, typeOf(building.id)).distance);
    for (auto [entity, transform, blueprint] : registry.view<const Transform, const Blueprint>().each())
        compare(entity, hitBuilding(ray, transform, typeOf(blueprint.id)).distance);
    return found;
}

void WorldPointer::update(const entt::registry& registry, entt::entity player, const Input& input, InventoryScreen& inventory, CraftScreen& craft,
                          SiteScreen& site, bool overUi) {
    screen = Ui::size(input.windowSize());
    mouse = Ui::toUi(input.mouse(), input.windowSize());
    showName = !overUi;
    // Over a line of the Nearby window, outline the thing it stands for.
    pointed = overUi ? inventory.itemUnderMouse(registry) : findUnderMouse(registry, input);
    if (pointed == entt::null || !registry.all_of<Transform>(pointed) || !meshOf(registry, pointed)) {
        pointed = entt::null;
        return;
    }
    inReach = isInReach(registry, player, pointed);
    bool left = input.wasPressed(Key::MouseLeft), right = input.wasPressed(Key::MouseRight);
    const Building* building = registry.try_get<Building>(pointed);
    if (overUi || (!left && !(right && building))) return;
    if (!inReach) inventory.say("Too far away");
    else if (right) site.show(registry, pointed);
    else if (registry.all_of<Item>(pointed)) inventory.show(registry, player, entt::null); // null is the ground
    else if (registry.all_of<Container>(pointed)) inventory.show(registry, player, pointed);
    else if (building && !typeOf(building->id).station.empty()) craft.show(registry, player, typeOf(building->id).station);
    else site.show(registry, pointed);
}

void WorldPointer::render(Renderer& renderer, const entt::registry& registry) const {
    if (pointed == entt::null) return;
    const Transform& transform = registry.get<Transform>(pointed);
    renderer.drawOutline(*meshOf(registry, pointed), transform.position, transform.angles, inReach ? 1.0f : 0.4f);
    if (!showName) return;
    const Item* item = registry.try_get<Item>(pointed);
    const Blueprint* blueprint = registry.try_get<Blueprint>(pointed);
    std::vector<std::string> lines{item        ? nameOf(*item)
                                   : blueprint ? typeOf(blueprint->id).name + " (blueprint)"
                                               : typeOf(registry.get<Building>(pointed).id).name};
    if (!inReach) lines.push_back("Too far away");
    else if (registry.all_of<Building>(pointed)) lines.push_back("Right click to take it apart");
    drawTooltip(renderer.ui, mouse, screen, lines);
}
