#include "crafting/CraftClient.h"

#include "storage/StorageClient.h"
#include "task/TaskClient.h"

#include <algorithm>
#include <deque>
#include <utility>

bool IsMaterial(const Recipe& recipe, const Item& item)
{
    return std::any_of(recipe.needs.begin(), recipe.needs.end(), [&](const RecipePart& part) { return part.type == item.type; });
}

static bool IsFarAway(vox::Scene& scene, const ItemRef& material)
{
    return material.ground.IsValid() && !IsInReach(FindOwnPlayer(scene), material.ground);
}

// 0 if there is none that we know. He leaves it when the material is far away
static vox::NetworkId GetOpenContainer(vox::Scene& scene, const ItemRef& material)
{
    const OpenContainer& open = scene.Get<OpenContainer>();
    return open.known && !IsFarAway(scene, material) ? open.id : 0;
}

std::string FindCraftProblem(vox::Scene& scene, const Recipe& recipe, const ItemRef& material)
{
    const auto& types = scene.Get<ItemTypes>();
    std::vector<const Item*> usable = FindUsableItems(GetReach(scene), GetOpenContainer(scene, material));
    if (IsFarAway(scene, material)) usable.push_back(FindItem(scene, material)); // he walks there

    const MissingParts missing = FindMissing(types, recipe, usable);
    if (missing.IsEmpty()) return "";
    std::string text;
    for (const RecipePart& part : missing.needs)
    {
        text += (text.empty() ? "needs " : ", ") + types.Get(part.type).name;
        if (part.count > 1) text += " x" + std::to_string(part.count);
    }
    if (missing.tool) text += (text.empty() ? "needs a tool for " : ", a tool for ") + recipe.tool;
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

// How the tool gets into his hands: first from what he wears, then from the open container, then from the ground.
static std::deque<Task> GetTasksForTool(vox::Scene& scene, const std::string& use, vox::NetworkId openContainer)
{
    const auto& types = scene.Get<ItemTypes>();
    const std::optional<Item>& hands = scene.Get<Equipment>().hands;
    if (use.empty() || (hands && HasUse(types.Get(hands->type), use))) return {};

    std::deque<Task> tasks = GetTasksToFreeHands(scene);
    std::optional<ItemPlace> tool;
    for (int i = 0; i < int(WearSlot::Count) && !tool; ++i) tool = FindTool(scene, {static_cast<WearSlot>(i)}, use);
    if (!tool && openContainer != 0) tool = FindTool(scene, {.world = openContainer}, use);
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

void OrderCraft(vox::Scene& scene, std::uint16_t recipe, const ItemRef& material)
{
    const vox::NetworkId openContainer = GetOpenContainer(scene, material);
    std::deque<Task> tasks = GetTasksForTool(scene, scene.Get<Recipes>().Find(recipe)->tool, openContainer); // before he walks, it is near him now
    if (IsFarAway(scene, material)) tasks.push_back(WalkToTask{material.ground.Get<vox::Networked>().id});
    tasks.push_back(CraftTask{recipe, openContainer});
    ReplaceTasks(scene, std::move(tasks));
}
