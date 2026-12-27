#include "placer.h"
#include "client/settings/settings.h"
#include "client/ui/style.h"
#include "client/world/looks.h"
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

    glm::vec3 ground(0);
    for (auto [entity, center, camera] : registry.view<const Transform, const Camera>().each())
        ground = camera.groundAt(input.mouse(), input.windowSize(), center.position);
    place = placeOnGrid({ground.x, ground.z}, turns);
    problem = placeProblem(registry, *id, place); // the server asks the same
    if (!input.wasPressed(Key::MouseLeft) || !problem.empty()) return {};

    BuildAction action;
    action.building = int(*id);
    action.position = {ground.x, ground.z};
    action.turns = turns;
    return action;
}

void Placer::render(Renderer& renderer, const Looks& looks) const {
    if (!id || !visible) return;
    glm::vec4 color = problem.empty() ? glm::vec4(0.45f, 0.90f, 0.45f, 0.6f) : glm::vec4(0.90f, 0.30f, 0.25f, 0.6f);
    renderer.drawPreview(looks.meshOf(*id), place.position, place.angles, color);
    drawTooltip(renderer.ui, mouse, screen, {problem.empty() ? typeOf(*id).name : problem, keyName(keyOf(Action::Turn)) + " to turn, right click to stop"});
}
