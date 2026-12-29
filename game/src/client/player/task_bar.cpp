#include "task_bar.h"
#include "client/ui/style.h"
#include "shared/building.h"
#include "shared/commands.h"
#include "shared/day.h"
#include <engine/scene/components.h>

// Sizes in UI pixels
static const int barWidth = 60, barHeight = 8;
static const int above = 12; // from the head to the bar, so the player's name fits between them

static std::string stepName(const entt::registry& registry, const Task& task) {
    if (task.grabbing != entt::null) return "Grabbing";
    if (task.walking || task.seconds == 0) return "Walking there"; // the last one takes no time
    if (task.kind == Task::Place) return "Placing";
    if (task.kind == Task::Craft) return "Crafting";
    if (task.kind == Task::Read) return "Reading";
    if (task.kind == Task::Eat) {
        const Item* item = registry.valid(task.target) ? registry.try_get<Item>(task.target) : nullptr;
        if (!item || !item->type().meal) return "Eating";
        const Meal::Kind kind = item->type().meal->kind;
        return kind == Meal::Drink ? "Drinking" : kind == Meal::Read ? "Reading" : "Eating";
    }
    if (task.kind == Task::Move) return "Moving";
    if (task.kind == Task::Sleep) return isEveryoneAsleep(registry) ? "Sleeping" : "Sleeping. Someone is still awake";
    if (task.kind == Task::Pick) return "Picking";
    if (task.kind == Task::Light) return task.recipe ? "Lighting it" : "Putting it out";
    if (task.kind == Task::Fuel) return "Adding fuel";
    if (task.kind == Task::Treat) return "Treating a wound";
    if (task.kind == Task::TakeOff) return "Taking the bandage off";
    if (task.kind == Task::Sharpen) return "Sharpening";
    if (task.kind == Task::Repair) return "Repairing";
    if (task.kind == Task::Wash) return "Washing";
    if (task.kind == Task::Chop) return "Chopping";
    if (task.kind == Task::Deliver) return "Adding materials";
    if (task.kind == Task::BreakGlass) return "Breaking the glass";
    if (task.kind == Task::TakeApart) return "Taking it apart";
    bool waiting = registry.valid(task.target) && registry.all_of<Blueprint>(task.target) && isSomeoneInside(registry, task.target);
    return waiting ? "Someone is in the way" : "Building";
}

void drawTaskBar(Ui& ui, const entt::registry& registry, entt::entity player, glm::ivec2 windowSize) {
    const Task* task = registry.try_get<Task>(player);
    if (!task) return;
    for (auto [entity, center, camera] : registry.view<const Transform, const Camera>().each()) {
        glm::vec3 head = registry.get<Transform>(player).position + glm::vec3(0, 2.2f, 0);
        glm::ivec2 place = Ui::toUi(camera.windowAt(head, windowSize, center.position), windowSize);
        glm::ivec2 bar = place - glm::ivec2(barWidth / 2, above + barHeight);
        // Not for walking, because you can see how far that is, and not for chopping: he has to judge that by his hits.
        bool chopping = task->kind == Task::Chop && task->grabbing == entt::null;
        if (!task->walking && !chopping && task->kind != Task::Sleep && task->seconds > 0) {
            drawBar(ui, {bar, {barWidth, barHeight}}, task->time / glm::max(task->seconds, 0.01f), redInk);
        }

        std::string name = stepName(registry, *task);
        if (task->waiting > 0) name += " (+" + std::to_string(task->waiting) + ")"; // what comes after it
        glm::ivec2 text(place.x - textWidth(Font::Hand, name) / 2, bar.y - 19);
        drawText(ui, Font::Hand, text + 1, name, {0, 0, 0, 0.7f}); // a shadow, to read it on any color
        drawText(ui, Font::Hand, text, name, bright);
    }
}
