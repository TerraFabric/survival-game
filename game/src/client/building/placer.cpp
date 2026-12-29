#include "placer.h"
#include "client/settings/settings.h"
#include "client/ui/style.h"
#include "client/world/looks.h"
#include "client/world/mouse_ray.h"
#include "shared/storeys.h"
#include <engine/platform/input.h>
#include <engine/renderer/renderer.h>

std::optional<BuildAction> Placer::update(const entt::registry& registry, entt::entity player, const Input& input, bool overUi) {
    if (input.wasPressed(Key::Escape) || (input.wasPressed(Key::MouseRight) && !overUi)) stop();
    if (!id) return {};
    if (input.wasPressed(keyOf(Action::Turn))) turns = (turns + 1) % 4;

    screen = Ui::size(input.windowSize());
    mouse = Ui::toUi(input.mouse(), input.windowSize());
    visible = !overUi;
    if (overUi) return {};

    // On the storey where he stands, and a roof one higher.
    const int storey = std::min(storeyAt(registry.get<Transform>(player).position.y), mostStoreys - 1);
    const MouseRay ray = mouseRay(registry, input);
    const std::optional<Block>& pane = typeOf(*id).glass; // he points at the opening, and not at the ground behind it
    const float height = placeOnGrid(*id, {0, 0}, turns, storey).position.y + (pane ? pane->center.y : 0);
    const glm::vec3 ground = ray.at((height - ray.ground.y) / ray.toCamera.y);
    place = snapToOpening(registry, *id, placeOnGrid(*id, {ground.x, ground.z}, turns, storey));
    problem = placeProblem(registry, *id, place); // the server asks the same
    if (!input.wasPressed(Key::MouseLeft) || !problem.empty()) return {};

    BuildAction action;
    action.building = int(*id);
    action.position = {ground.x, ground.z};
    action.turns = turns;
    action.storey = storey;
    return action;
}

void Placer::render(Renderer& renderer, const Looks& looks) const {
    if (!id || !visible) return;
    glm::vec4 color = problem.empty() ? glm::vec4(0.45f, 0.90f, 0.45f, 0.6f) : glm::vec4(0.90f, 0.30f, 0.25f, 0.6f);
    renderer.drawPreview(looks.meshOf(*id), place.position, place.angles, color);
    drawTooltip(renderer.ui, mouse, screen, {problem.empty() ? typeOf(*id).name : problem, keyName(keyOf(Action::Turn)) + " to turn, right click to stop"});
}
