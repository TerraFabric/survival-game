#include "item_placer.h"
#include "client/settings/settings.h"
#include "client/ui/style.h"
#include "client/world/mouse_ray.h"
#include "shared/placing.h"
#include <engine/platform/input.h>
#include <engine/renderer/renderer.h>
#include <glm/gtc/constants.hpp>

void ItemPlacer::start(entt::entity newItem, int newCount) {
    item = newItem;
    count = newCount;
    left = -1;
    visible = false; // until the mouse is over the world
}

std::optional<ItemAction> ItemPlacer::update(const entt::registry& registry, entt::entity player, const Input& input, bool overUi) {
    if (input.wasPressed(Key::Escape) || (input.wasPressed(Key::MouseRight) && !overUi)) stop();
    // Used up, taken by someone, or he walked away from what it is in. If it lies in the world, he walks to it himself.
    if (!registry.valid(item) || (!registry.all_of<Transform>(item) && !canReach(registry, player, item))) stop();
    if (!isActive()) return {};
    if (left < 0) left = registry.get<Item>(item).count;
    if (input.wasPressed(keyOf(Action::Turn))) turns = (turns + 1) % 16;

    screen = Ui::size(input.windowSize());
    mouse = Ui::toUi(input.mouse(), input.windowSize());
    visible = !overUi;
    if (overUi) return {};

    findPlace(registry, input);
    if (!input.wasPressed(Key::MouseLeft) || !problem.empty()) return {};

    ItemAction action = placeHere();
    left -= count; // counted here, because each one takes a while on the server
    if (count == 0 || left <= 0) stop(); // that was all of it
    return action;
}

std::optional<ItemAction> ItemPlacer::dropAtMouse(const entt::registry& registry, const Input& input, entt::entity dropped) {
    start(dropped, 0);
    findPlace(registry, input);
    ItemAction action = placeHere();
    stop();
    if (!problem.empty()) return {};
    return action;
}

ItemAction ItemPlacer::placeHere() const {
    ItemAction action{ItemAction::Place, item};
    action.count = count;
    action.position = place.position;
    action.angle = place.angles.y;
    return action;
}

void ItemPlacer::findPlace(const entt::registry& registry, const Input& input) {
    const PointedSurface surface = surfaceAt(registry, mouseRay(registry, input)); // the server looks for it and asks the same
    place.position = surface.position;
    place.angles.y = glm::two_pi<float>() / 16 * float(turns);
    problem = surface.onTop ? placeItemProblem(registry, place.position) : "Nothing to stand on, point at a top";
}

void ItemPlacer::render(Renderer& renderer, const entt::registry& registry) const {
    if (!isActive() || !visible || !registry.valid(item)) return;
    glm::vec4 color = problem.empty() ? glm::vec4(0.45f, 0.90f, 0.45f, 0.75f) : glm::vec4(0.90f, 0.30f, 0.25f, 0.75f);
    if (const Model* model = registry.try_get<Model>(item)) renderer.drawPreview(*model->mesh, place.position, place.angles, color);
    drawTooltip(renderer.ui, mouse, screen, {problem.empty() ? registry.get<Item>(item).type().name : problem, keyName(keyOf(Action::Turn)) + " to turn, right click to stop"});
}
