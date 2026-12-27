#include "world_pointer.h"
#include "inventory_screen.h"
#include "client/crafting/craft_screen.h"
#include "shared/items.h"
#include "shared/stations.h"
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

static entt::entity findUnderMouse(const entt::registry& registry, const Input& input) {
    entt::entity found = entt::null;
    for (auto [cameraEntity, place, camera] : registry.view<const Transform, const Camera>().each()) {
        glm::vec3 ground = camera.groundAt(input.mouse(), input.windowSize(), place.position);
        float extra = 2 / camera.pixelsPerUnit; // 2 pixels around it, or nails would be hard to hit
        float closest = -std::numeric_limits<float>::infinity();
        for (auto [entity, transform, model] : registry.view<const Transform, const Model>().each()) {
            if (!registry.any_of<Item, Container, Station>(entity)) continue;
            float distance = hit(transform, *model.mesh, ground, camera.back(), extra);
            if (distance <= closest) continue;
            closest = distance;
            found = entity;
        }
    }
    return found;
}

void WorldPointer::update(const entt::registry& registry, entt::entity player, const Input& input, InventoryScreen& inventory, CraftScreen& craft, bool overUi) {
    screen = Ui::size(input.windowSize());
    mouse = Ui::toUi(input.mouse(), input.windowSize());
    showName = !overUi;
    // Over a line of the Nearby window, outline the thing it stands for.
    pointed = overUi ? inventory.itemUnderMouse(registry) : findUnderMouse(registry, input);
    if (pointed == entt::null || !registry.all_of<Transform, Model>(pointed)) {
        pointed = entt::null;
        return;
    }
    inReach = isInReach(registry, player, pointed);
    if (overUi || !input.wasPressed(Key::MouseLeft)) return;
    const Station* station = registry.try_get<Station>(pointed);
    if (station && inReach) craft.show(station->id);
    else if (inReach) inventory.show(registry, player, registry.all_of<Container>(pointed) ? pointed : entt::entity(entt::null)); // null is the ground
    else inventory.say("Too far away");
}

void WorldPointer::render(Renderer& renderer, const entt::registry& registry) const {
    if (pointed == entt::null) return;
    const Transform& transform = registry.get<Transform>(pointed);
    renderer.drawOutline(*registry.get<Model>(pointed).mesh, transform.position, transform.angles, inReach ? 1.0f : 0.4f);
    if (!showName) return;
    const Item* item = registry.try_get<Item>(pointed);
    const Station* station = registry.try_get<Station>(pointed);
    std::vector<std::string> lines{item ? nameOf(*item) : station ? typeOf(station->id).name : registry.get<Container>(pointed).name};
    if (!inReach) lines.push_back("Too far away");
    drawTooltip(renderer.ui, mouse, screen, lines);
}
