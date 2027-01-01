#include "crafting/CraftClient.h"

#include "skills/SkillTypes.h"
#include "skills/Skills.h"
#include "storage/Storage.h"
#include "storage/StorageTypes.h"
#include "task/TaskClient.h"

#include <algorithm>
#include <deque>
#include <utility>

bool IsMaterial(const Recipe& recipe, const Item& item)
{
    return std::any_of(recipe.needs.begin(), recipe.needs.end(), [&](const RecipePart& part) { return part.type == item.type; });
}

// Where he has to go first. Not valid if he can stay here
static vox::Entity FindFarAway(vox::Scene& scene, const CraftTarget& target)
{
    const vox::Entity thing = target.station.IsValid() ? target.station : target.material.ground;
    return thing.IsValid() && !IsInReach(FindOwnPlayer(scene), thing) ? thing : vox::Entity();
}

MissingParts FindMissingParts(vox::Scene& scene, const Recipe& recipe, const CraftTarget& target)
{
    const auto& types = scene.Get<ItemTypes>();
    const auto& skills = scene.Get<Skills>();
    Reach reach = GetReach(scene);
    if (!FindFarAway(scene, target).IsValid())
        return FindMissing(types, recipe, FindUsableItems(reach), skills, IsAtStation(reach, recipe));

    // What is around him now stays behind. We only count on what he takes along, and on what he goes to.
    reach.player = {}; // reaches nothing
    std::vector<const Item*> usable = FindUsableItems(reach);
    if (target.material.ground.IsValid()) usable.push_back(FindItem(scene, target.material));
    const bool goesToStation = target.station.IsValid() && GetStorageType(scene, target.station).station == recipe.station;
    return FindMissing(types, recipe, usable, skills, goesToStation || IsAtStation(reach, recipe));
}

std::string GetNeededLevel(vox::Scene& scene, const Recipe& recipe)
{
    return scene.Get<SkillTypes>().Get(*recipe.skill).name + " " + std::to_string(recipe.level);
}

// "needs a, b"
static void AddProblem(std::string& text, const std::string& what)
{
    text += (text.empty() ? "needs " : ", ") + what;
}

std::string FindCraftProblem(vox::Scene& scene, const Recipe& recipe, const CraftTarget& target)
{
    const MissingParts missing = FindMissingParts(scene, recipe, target);
    std::string text;
    if (missing.level) AddProblem(text, GetNeededLevel(scene, recipe)); // first: the others don't help him without it
    for (const RecipePart& part : missing.needs)
        AddProblem(text, scene.Get<ItemTypes>().Get(part.type).name + (part.count > 1 ? " x" + std::to_string(part.count) : ""));
    if (missing.tool) AddProblem(text, "a tool for " + recipe.tool);
    if (missing.station) AddProblem(text, "a " + recipe.station);
    return text;
}

// In one container. None if it isn't there
static std::optional<ItemPlace> FindTool(vox::Scene& scene, const ContainerPlace& place, const std::string& use)
{
    const Container* container = FindContainer(GetReach(scene), place);
    if (!container) return {};
    for (std::size_t i = 0; i < container->items.size(); ++i)
    {
        const std::uint16_t type = container->items[i].type;
        if (!HasUse(scene.Get<ItemTypes>().Get(type), use)) continue;
        ItemPlace tool{.index = static_cast<std::uint16_t>(i), .type = type, .world = place.world};
        if (place.world == 0) tool.worn = place.worn;
        return tool;
    }
    return {};
}

// How the tool gets into his hands: first from what he wears, then from the containers around him, then from the ground.
static std::deque<Task> GetTasksForTool(vox::Scene& scene, const std::string& use)
{
    const auto& types = scene.Get<ItemTypes>();
    const std::optional<Item>& hands = scene.Get<Equipment>().hands;
    if (use.empty() || (hands && HasUse(types.Get(hands->type), use))) return {};

    std::deque<Task> tasks = GetTasksToFreeHands(scene);
    std::optional<ItemPlace> tool;
    for (int i = 0; i < int(WearSlot::Count) && !tool; ++i) tool = FindTool(scene, {static_cast<WearSlot>(i)}, use);
    for (vox::Entity container : FindContainersInReach(scene, FindOwnPlayer(scene)))
        if (!tool) tool = FindTool(scene, {.world = container.Get<vox::Networked>().id}, use);
    if (tool)
    {
        tasks.push_back(EquipTask{*tool});
        return tasks;
    }
    for (auto [entity, networked, ground] : scene.Each<vox::Networked, GroundItem>())
    {
        if (!IsInReach(FindOwnPlayer(scene), entity) || !HasUse(types.Get(ground.item.type), use)) continue;
        tasks.push_back(GrabTask{networked.id, 1}); // his hands are free then, so it goes there
        break;
    }
    return tasks;
}

void OrderCraft(vox::Scene& scene, std::uint16_t recipe, const CraftTarget& target)
{
    const vox::Entity farAway = FindFarAway(scene, target);
    std::deque<Task> tasks = GetTasksForTool(scene, scene.Get<Recipes>().Find(recipe)->tool);
    if (farAway.IsValid()) tasks.push_front(WalkToTask{farAway.Get<vox::Networked>().id}); // first, because he may drop a load for the tool
    tasks.push_back(CraftTask{recipe});
    ReplaceTasks(scene, std::move(tasks));
}
