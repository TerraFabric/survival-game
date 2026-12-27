#include "world_pointer.h"
#include "inventory_screen.h"
#include "client/building/site_screen.h"
#include "client/crafting/craft_screen.h"
#include "client/crafting/station_menu.h"
#include "shared/items.h"
#include "shared/building.h"
#include "shared/trees.h"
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
    // The trunk of a tree first, and the leaves only when there is nothing else, because they cover a lot.
    for (bool trunk : {true, false}) {
        if (!trunk && found != entt::null) break;
        for (auto [entity, transform, tree, model] : registry.view<const Transform, const Tree, const Model>().each()) {
            glm::vec3 low = trunk ? glm::vec3(-0.25f, 0, -0.25f) : model.mesh->low, high = trunk ? glm::vec3(0.25f, 2, 0.25f) : model.mesh->high;
            if (!tree.falling) compare(entity, hitBox(ray, transform, low, high));
        }
    }
    return found;
}

std::optional<Task> WorldPointer::update(const entt::registry& registry, entt::entity player, const Input& input, InventoryScreen& inventory,
                                         CraftScreen& craft, SiteScreen& site, StationMenu& stationMenu, bool overUi) {
    screen = Ui::size(input.windowSize());
    mouse = Ui::toUi(input.mouse(), input.windowSize());
    showName = !overUi;
    forRightClick = false;
    // Over a line of the Nearby window, outline the thing it stands for. With a menu, the one it is about.
    if (!overUi) pointed = findUnderMouse(registry, input);
    else if (inventory.itemOfMenu() != entt::null) pointed = inventory.itemOfMenu();
    else pointed = inventory.itemUnderMouse(registry);
    if (pointed == entt::null || !registry.all_of<Transform>(pointed) || !meshOf(registry, pointed)) {
        pointed = entt::null;
        return {};
    }
    inReach = isInReach(registry, player, pointed);
    bool left = input.wasPressed(Key::MouseLeft), right = input.wasPressed(Key::MouseRight);
    const Building* building = registry.try_get<Building>(pointed);
    const Tree* tree = registry.try_get<Tree>(pointed);
    problem = tree ? chopProblem(registry, player, usableItems(registry, player), pointed) : "";
    const bool isItem = registry.all_of<Item>(pointed);
    const bool isStation = building && !typeOf(building->id).station.empty();
    forRightClick = (isItem || isStation || (building && inReach)) && !overUi;
    right &= forRightClick; // anywhere else, the right button is for looking around
    if (overUi || (!left && !right)) return {};
    if (tree) {
        if (problem.empty() || !inReach) return Task{Task::Chop, 0, pointed}; // he walks there first
        inventory.say(problem);
        return {};
    }
    if (right && isItem) inventory.showMenu(registry, player, pointed);
    else if (right && isStation) stationMenu.show(pointed, mouse);
    else if (right) site.show(registry, pointed);
    else if (!inReach) return Task{Task::Approach, 0, pointed}; // the server tells us when he is there
    else open(registry, player, pointed, inventory, craft, site);
    return {};
}

void WorldPointer::open(const entt::registry& registry, entt::entity player, entt::entity thing, InventoryScreen& inventory, CraftScreen& craft,
                        SiteScreen& site) const {
    const Building* building = registry.try_get<Building>(thing);
    if (registry.all_of<Item>(thing)) inventory.show(registry, player, entt::null); // null is the ground
    else if (registry.all_of<Container>(thing)) inventory.show(registry, player, thing);
    else if (building && !typeOf(building->id).station.empty()) craft.show(registry, player, typeOf(building->id).station);
    else if (building || registry.all_of<Blueprint>(thing)) site.show(registry, thing);
}

void WorldPointer::render(Renderer& renderer, const entt::registry& registry) const {
    if (pointed == entt::null) return;
    const Transform& transform = registry.get<Transform>(pointed);
    renderer.drawOutline(*meshOf(registry, pointed), transform.position, transform.angles, inReach ? 1.0f : 0.4f);
    if (!showName) return;
    const Item* item = registry.try_get<Item>(pointed);
    if (const Tree* tree = registry.try_get<Tree>(pointed)) {
        const TreeType& type = typeOf(tree->id);
        drawTooltip(renderer.ui, mouse, screen, {type.name, problem.empty() || !inReach ? "Click to chop" : problem});
        return;
    }
    const Blueprint* blueprint = registry.try_get<Blueprint>(pointed);
    std::vector<std::string> lines{item        ? nameOf(*item)
                                   : blueprint ? typeOf(blueprint->id).name + " (blueprint)"
                                               : typeOf(registry.get<Building>(pointed).id).name};
    if (item) lines.push_back("Right click to take or place it");
    else if (const Building* building = registry.try_get<Building>(pointed); building && !typeOf(building->id).station.empty()) lines.push_back("Right click to make something");
    else if (!inReach) lines.push_back("Click to walk there");
    else if (registry.all_of<Building>(pointed)) lines.push_back("Right click to take it apart");
    drawTooltip(renderer.ui, mouse, screen, lines);
}
