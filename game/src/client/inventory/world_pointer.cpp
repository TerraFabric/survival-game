#include "world_pointer.h"
#include "inventory_screen.h"
#include "client/building/building_menu.h"
#include "client/building/site_screen.h"
#include "client/crafting/craft_screen.h"
#include "shared/clothes.h"
#include "shared/items.h"
#include "shared/lamps.h"
#include "shared/building.h"
#include "shared/components.h"
#include "shared/plants.h"
#include "shared/trees.h"
#include "shared/zombies.h"
#include "client/ui/style.h"
#include "client/world/cutaway.h"
#include "client/world/mouse_ray.h"
#include <engine/animation/animator.h>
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

// Does it do something for the player, besides standing there?
static bool isForUse(const entt::registry& registry, entt::entity building, const BuildingType& type) {
    const bool canBeLit = type.light && type.light->minutes > 0;
    const Glass* glass = registry.try_get<Glass>(building);
    if (glass && !glass->broken) return true;
    return canBeLit || type.bed || type.sharpens || !type.station.empty() || registry.any_of<Container, Door>(building);
}

entt::entity findUnderMouse(const entt::registry& registry, const Input& input, bool isBuilding) {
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
        if (ray.isNear(transform.position) && model.visibleTo > transform.position.y) compare(entity, hitBox(ray, transform, model.mesh->low - extra, model.mesh->high + extra));
    // Each box of these on its own, so we can point at what is in a shelf or behind a fence.
    for (auto [entity, transform, building] : registry.view<const Transform, const Building>().each()) {
        if (!ray.isNear(transform.position)) continue;
        const BuildingType& type = typeOf(building.id);
        if (isBuilding || isForUse(registry, entity, type)) compare(entity, hitBuilding(ray, transform, type, visibleTo(registry, entity)).distance);
    }
    for (auto [entity, transform, blueprint] : registry.view<const Transform, const Blueprint>().each())
        compare(entity, hitBuilding(ray, transform, typeOf(blueprint.id)).distance);
    for (auto [entity, transform, animator] : registry.view<const Transform, const Corpse, const Animator>().each())
        if (!animator.hidden) compare(entity, hitBox(ray, transform, {-0.35f, 0, -0.95f}, {0.35f, 0.35f, 0.95f})); // about as large as someone who lies there
    // Nothing happens with these, but he should be able to aim at one that stands in front of an item.
    for (auto [entity, transform, zombie] : registry.view<const Transform, const Zombie>(entt::exclude<Corpse>).each())
        compare(entity, hitBox(ray, transform, {-0.35f, 0, -0.35f}, {0.35f, 1.9f, 0.35f}));
    // The trunk of a tree first, and the leaves only when there is nothing else, because they cover a lot.
    for (bool trunk : {true, false}) {
        if (!trunk && found != entt::null) break;
        for (auto [entity, transform, tree, model] : registry.view<const Transform, const Tree, const Model>().each()) {
            if (!ray.isNear(transform.position)) continue;
            glm::vec3 low = trunk ? glm::vec3(-0.25f, 0, -0.25f) : model.mesh->low, high = trunk ? glm::vec3(0.25f, 2, 0.25f) : model.mesh->high;
            if (!tree.falling) compare(entity, hitBox(ray, transform, low, high));
        }
    }
    if (found == entt::null) // also a lot of leaves
        for (auto [entity, transform, plant, model] : registry.view<const Transform, const Plant, const Model>().each())
            if (ray.isNear(transform.position)) compare(entity, hitBox(ray, transform, model.mesh->low, model.mesh->high));
    return found;
}

// Is there a window that a left click can show?
static bool opensSomething(const entt::registry& registry, entt::entity thing) {
    const Building* building = registry.try_get<Building>(thing);
    return !building || registry.all_of<Container>(thing) || !typeOf(building->id).station.empty();
}

std::optional<Task> WorldPointer::update(const entt::registry& registry, entt::entity player, const Input& input, InventoryScreen& inventory,
                                         CraftScreen& craft, SiteScreen& site, BuildingMenu& buildingMenu, bool isBuilding, bool overUi) {
    screen = Ui::size(input.windowSize());
    mouse = Ui::toUi(input.mouse(), input.windowSize());
    showName = !overUi;
    forRightClick = false;
    // Over a line of the Nearby window, outline the thing it stands for. With a menu, the one it is about.
    if (!overUi) pointed = findUnderMouse(registry, input, isBuilding);
    else if (inventory.itemOfMenu() != entt::null) pointed = inventory.itemOfMenu();
    else if (buildingMenu.isOpen()) pointed = buildingMenu.thing();
    else pointed = inventory.itemUnderMouse(registry);
    if (pointed == entt::null || !registry.all_of<Transform>(pointed) || (!meshOf(registry, pointed) && !registry.all_of<Corpse>(pointed))) {
        pointed = entt::null;
        return {};
    }
    inReach = isInReach(registry, player, pointed);
    bool left = input.wasPressed(Key::MouseLeft), right = input.wasPressed(Key::MouseRight);
    const Tree* tree = registry.try_get<Tree>(pointed);
    const bool isPlant = registry.all_of<Plant>(pointed), growsHere = tree || isPlant;
    problem = tree ? chopProblem(registry, player, usableItems(registry, player), pointed) : isPlant ? pickProblem(registry, player, pointed) : "";
    const bool isItem = registry.all_of<Item>(pointed);
    forRightClick = !growsHere && !overUi;
    right &= forRightClick; // anywhere else, the right button is for looking around
    if (overUi || (!left && !right)) return {};
    if (growsHere) {
        const bool nothingOnIt = isPlant && !registry.get<Plant>(pointed).isRipe();
        if (problem.empty() || (!inReach && !nothingOnIt)) return Task{tree ? Task::Chop : Task::Pick, 0, pointed}; // he walks there first
        inventory.say(problem);
        return {};
    }
    if (left && canOpen(registry, pointed)) return Task{Task::Open, !isOpen(registry, pointed), pointed}; // he walks there first
    if (right && isItem) inventory.showMenu(registry, player, pointed);
    else if (right && !registry.all_of<Corpse>(pointed)) buildingMenu.show(pointed, mouse);
    else if (!opensSomething(registry, pointed)) return {}; // a fence only has its right click menu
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
    else if (registry.all_of<Blueprint>(thing)) site.show(thing);
}

void WorldPointer::render(Renderer& renderer, const entt::registry& registry) const {
    if (pointed == entt::null) return;
    const Transform& transform = registry.get<Transform>(pointed);
    if (const Mesh* mesh = meshOf(registry, pointed)) renderer.drawOutline(*mesh, transform.position, transform.angles, inReach ? 1.0f : 0.4f);
    if (!showName) return;
    if (registry.all_of<Corpse>(pointed)) {
        drawTooltip(renderer.ui, mouse, screen, {registry.get<Container>(pointed).name, "Click to see what is on it"});
        return;
    }
    const Item* item = registry.try_get<Item>(pointed);
    if (const Tree* tree = registry.try_get<Tree>(pointed)) {
        const TreeType& type = typeOf(tree->id);
        drawTooltip(renderer.ui, mouse, screen, {type.name, problem.empty() || !inReach ? "Click to chop" : problem});
        return;
    }
    if (const Plant* plant = registry.try_get<Plant>(pointed)) {
        drawTooltip(renderer.ui, mouse, screen, {typeOf(plant->id).name, plant->isRipe() ? "Click to pick" : problem});
        return;
    }
    const Blueprint* blueprint = registry.try_get<Blueprint>(pointed);
    std::vector<std::string> lines{item        ? nameOf(*item)
                                   : blueprint ? typeOf(blueprint->id).name + " (blueprint)"
                                               : typeOf(registry.get<Building>(pointed).id).name};
    if (std::string text = lampText(registry, pointed); !text.empty()) lines.push_back(text);
    if (item) {
        for (const std::string& text : conditionTexts(registry, pointed)) lines.push_back(text);
        for (const std::string& text : clothingTexts(registry, pointed)) lines.push_back(text);
    }
    if (isWeak(registry, pointed)) lines.push_back("It won't hold much longer");
    if (canOpen(registry, pointed)) lines.push_back(std::string(isOpen(registry, pointed) ? "Click to close the " : "Click to open the ") + (registry.all_of<Door>(pointed) ? "door" : "window"));
    if (item) lines.push_back("Right click to take or place it");
    else lines.push_back("Right click for what you can do");
    drawTooltip(renderer.ui, mouse, screen, lines);
}
