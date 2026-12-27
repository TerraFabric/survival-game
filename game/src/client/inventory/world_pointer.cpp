#include "world_pointer.h"
#include "inventory_screen.h"
#include "client/building/site_screen.h"
#include "client/crafting/craft_screen.h"
#include "shared/items.h"
#include "shared/building.h"
#include "client/ui/style.h"
#include <engine/platform/input.h>
#include <engine/renderer/renderer.h>
#include <engine/scene/components.h>
#include <limits>

// Follows the line from the ground towards the camera, and returns how far along it leaves the box around
// a shape: the further, the closer to the camera. Returns -infinity if the line misses the box.
static float hit(const Transform& transform, const Mesh& mesh, glm::vec3 ground, glm::vec3 toCamera, float extra) {
    // Turn the line instead of the box, then the sides of the box are straight. Things here only turn around y.
    float c = glm::cos(-transform.angles.y), s = glm::sin(-transform.angles.y);
    auto turn = [&](glm::vec3 v) { return glm::vec3(c * v.x + s * v.z, v.y, -s * v.x + c * v.z); };
    glm::vec3 start = turn(ground - transform.position), direction = turn(toCamera);

    float enter = -std::numeric_limits<float>::infinity(), leave = -enter;
    for (int axis = 0; axis < 3; ++axis) {
        float low = mesh.low[axis] - extra - start[axis], high = mesh.high[axis] + extra - start[axis];
        if (glm::abs(direction[axis]) < 0.0001f) { // it runs along these two sides, so it is between them or not
            if (low > 0 || high < 0) return -std::numeric_limits<float>::infinity();
            continue;
        }
        float a = low / direction[axis], b = high / direction[axis];
        enter = glm::max(enter, glm::min(a, b));
        leave = glm::min(leave, glm::max(a, b));
    }
    return enter <= leave ? leave : -std::numeric_limits<float>::infinity();
}

// Blueprints look different, so they have no Model.
static const Mesh* meshOf(const entt::registry& registry, entt::entity entity) {
    if (const Model* model = registry.try_get<Model>(entity)) return model->mesh;
    const Preview* preview = registry.try_get<Preview>(entity);
    return preview ? preview->mesh : nullptr;
}

static entt::entity findUnderMouse(const entt::registry& registry, const Input& input) {
    entt::entity found = entt::null;
    for (auto [cameraEntity, place, camera] : registry.view<const Transform, const Camera>().each()) {
        glm::vec3 ground = camera.groundAt(input.mouse(), input.windowSize(), place.position);
        float extra = 2 / camera.pixelsPerUnit; // 2 pixels around it, or nails would be hard to hit
        float closest = -std::numeric_limits<float>::infinity();
        for (auto [entity, transform] : registry.view<const Transform>().each()) {
            const Mesh* mesh = meshOf(registry, entity);
            if (!mesh || !registry.any_of<Item, Building, Blueprint>(entity)) continue;
            float distance = hit(transform, *mesh, ground, camera.back(), extra);
            if (distance <= closest) continue;
            closest = distance;
            found = entity;
        }
    }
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
    else if (building && !typeOf(building->id).station.empty()) craft.show(typeOf(building->id).station);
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
