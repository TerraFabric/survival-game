#include "task_bar.h"
#include "client/ui/style.h"
#include "shared/building.h"
#include "shared/commands.h"
#include "shared/crafting.h"
#include "shared/trees.h"
#include <engine/scene/components.h>

// Sizes in UI pixels
static const int barWidth = 56, barHeight = 6;
static const int above = 12; // from the head to the bar, so the player's name fits between them

static std::string stepName(const entt::registry& registry, const Task& task) {
    auto itemName = [&](entt::entity entity, int count) {
        const Item* item = registry.valid(entity) ? registry.try_get<Item>(entity) : nullptr;
        return item ? " " + nameOf({item->id, count}) : "";
    };
    if (task.grabbing != entt::null) return "Grabbing" + itemName(task.grabbing, task.count);
    if (task.walking) return "Walking there";
    if (task.kind == Task::Place) return "Placing" + itemName(task.target, task.amount);
    if (task.kind == Task::Craft) return "Making " + allRecipes()[task.recipe].name;
    if (task.kind == Task::Read) return "Reading" + itemName(task.target, 1);
    if (task.kind == Task::Move) return "Moving" + itemName(task.target, task.count);
    if (task.kind == Task::Chop) return "Chopping";
    if (task.kind == Task::Deliver) return "Adding materials";
    if (task.kind == Task::TakeApart) return "Taking it apart";
    bool waiting = registry.valid(task.target) && registry.all_of<Blueprint>(task.target) && isSomeoneInside(registry, task.target);
    return waiting ? "Someone is in the way" : "Building";
}

static float progress(const entt::registry& registry, const Task& task) {
    if (task.kind == Task::Chop && task.grabbing == entt::null && registry.valid(task.target))
        if (const Tree* tree = registry.try_get<Tree>(task.target)) // the whole tree, and not only this hit
            return float(tree->hits) / float(typeOf(tree->id).hits);
    return glm::clamp(task.time / glm::max(task.seconds, 0.01f), 0.0f, 1.0f);
}

void drawTaskBar(Ui& ui, const entt::registry& registry, entt::entity player, glm::ivec2 windowSize) {
    const Task* task = registry.try_get<Task>(player);
    if (!task) return;
    for (auto [entity, center, camera] : registry.view<const Transform, const Camera>().each()) {
        glm::vec3 head = registry.get<Transform>(player).position + glm::vec3(0, 2.2f, 0);
        glm::ivec2 place = Ui::toUi(camera.windowAt(head, windowSize, center.position), windowSize);
        glm::ivec2 bar = place - glm::ivec2(barWidth / 2, above + barHeight);
        if (!task->walking) { // you can see how far that is
            ui.box(bar, {barWidth, barHeight}, {0, 0, 0, 0.8f});
            ui.box(bar + 1, {int(float(barWidth - 2) * progress(registry, *task)), barHeight - 2}, yellow);
        }

        std::string name = stepName(registry, *task);
        if (task->waiting > 0) name += " (+" + std::to_string(task->waiting) + ")"; // what comes after it
        glm::ivec2 text(place.x - Ui::textWidth(name) / 2, bar.y - 10);
        ui.text(text + 1, name, {0, 0, 0, 0.7f}); // a shadow, to read it on any color
        ui.text(text, name, bright);
    }
}
