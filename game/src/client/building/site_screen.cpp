#include "site_screen.h"
#include "client/ui/work_details.h"
#include <engine/platform/input.h>
#include <format>

static const glm::ivec2 windowSize(190, 160); // in UI pixels
enum { Add, Build, Remove }; // the buttons. A finished building only has the last one

void SiteScreen::show(const entt::registry& registry, entt::entity newTarget) {
    target = newTarget;
    isBlueprint = registry.all_of<Blueprint>(target);
    panel.open = true;
}

Rect SiteScreen::button(int number) const {
    const int width = 56;
    return {panel.position + glm::ivec2(6 + number * (width + 5), windowSize.y - 20), {width, 14}};
}

bool SiteScreen::isDoing(const entt::registry& registry, entt::entity player, Task::Kind kind) const {
    const Task* task = registry.try_get<Task>(player);
    return task && task->kind == kind && task->target == target;
}

bool SiteScreen::isBusy(const entt::registry& registry, entt::entity player) const {
    return isDoing(registry, player, Task::Deliver) || isDoing(registry, player, Task::Build) || isDoing(registry, player, Task::TakeApart);
}

SiteScreen::Request SiteScreen::update(const entt::registry& registry, entt::entity player, const Input& input, bool covered) {
    // It can be gone, or finished in the meantime. Then a click must not suddenly mean something else.
    bool same = registry.valid(target) && (isBlueprint ? registry.all_of<Blueprint>(target) : registry.all_of<Building>(target));
    if (!same || !isInReach(registry, player, target)) panel.open = false;
    bool wasOpen = panel.open;
    panel.update(input, windowSize, covered);
    if (!wasOpen) return {};

    bool busy = isBusy(registry, player);
    if (!panel.open) return busy ? Request{{}, Task{}} : Request{}; // closed by the player
    if (!input.wasPressed(Key::MouseLeft)) return {};

    if (isBlueprint && panel.isOver(button(Add))) return {{}, Task{isDoing(registry, player, Task::Deliver) ? Task::None : Task::Deliver, 0, target}};
    if (isBlueprint && panel.isOver(button(Build))) {
        if (isDoing(registry, player, Task::Build)) return {{}, Task{}};
        if (buildProblem(registry, player, target).empty()) return {{}, Task{Task::Build, 0, target}};
    }
    if (panel.isOver(button(Remove))) {
        if (isBlueprint) return {BuildAction{BuildAction::Cancel, target}, {}};
        if (busy) return {{}, Task{}};
        if (takeApartProblem(registry, player, target).empty()) return {{}, Task{Task::TakeApart, 0, target}};
    }
    return {};
}

void SiteScreen::render(Ui& ui, const entt::registry& registry, entt::entity player) const {
    if (!panel.open || !registry.valid(target)) return;
    const Blueprint* blueprint = registry.try_get<Blueprint>(target);
    const Building* building = registry.try_get<Building>(target);
    if (isBlueprint ? !blueprint : !building) return;
    const BuildingType& type = typeOf(blueprint ? blueprint->id : building->id);
    panel.draw(ui, blueprint ? type.name + " (blueprint)" : type.name);

    std::vector<entt::entity> usable = usableItems(registry, player);
    glm::ivec2 place = panel.position + glm::ivec2(6, Panel::titleHeight + 2), foot = button(0).position - glm::ivec2(0, 19);
    const int width = windowSize.x - 12;
    WorkDetails details(ui, place, width, foot.y);
    bool canAdd = false;
    if (blueprint) {
        details.head("Materials, delivered / needed");
        for (size_t i = 0; i < type.materials.size(); ++i) {
            const Work::Part& part = type.materials[i];
            int delivered = blueprint->delivered[i], here = countOf(registry, usable, part.item);
            bool done = delivered >= part.count;
            canAdd |= !done && here > 0;
            std::string name = typeOf(part.item).name + (!done && here > 0 ? std::format(", {} here", here) : "");
            details.line(part.item, name, std::format("{} / {}", delivered, part.count), done ? green : here > 0 ? yellow : red);
        }
    } else {
        details.head("Gives back");
        for (const Work::Part& part : type.materials)
            if (part.count / 2 > 0) details.line(part.item, typeOf(part.item).name, std::format("x{}", part.count / 2), bright);
    }
    details.tools(registry, usable, type);
    if (blueprint) {
        if (type.skill) details.head("Skill");
        details.skill(registry, player, type);
    }

    // At the bottom: what is in the way, or how long it takes. How far it is, is above the player's head
    std::string problem = blueprint ? buildProblem(registry, player, target) : takeApartProblem(registry, player, target);
    bool busy = isBusy(registry, player);
    if (!problem.empty() && !busy) {
        ui.text(foot + glm::ivec2(0, 5), problem, red);
    } else if (blueprint && isSomeoneInside(registry, target)) {
        ui.text(foot + glm::ivec2(0, 5), "Someone is in the way", red);
    } else {
        ui.text(foot + glm::ivec2(0, 5), std::format("{:g} seconds", blueprint ? type.seconds : takeApartSeconds(type)), dim);
        if (blueprint) drawTextRight(ui, foot + glm::ivec2(width, 5), experienceText(type), dim);
    }
    if (blueprint) {
        bool adding = isDoing(registry, player, Task::Deliver), building = isDoing(registry, player, Task::Build);
        drawButton(ui, panel, button(Add), adding ? "Stop" : "Add", adding || canAdd);
        drawButton(ui, panel, button(Build), building ? "Stop" : "Build", building || problem.empty());
        drawButton(ui, panel, button(Remove), "Cancel", true);
    } else {
        drawButton(ui, panel, button(Remove), busy ? "Stop" : "Take apart", busy || problem.empty());
    }
}
