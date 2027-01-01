#include "crafting/CraftServer.h"

#include "crafting/Recipes.h"
#include "items/ItemServer.h"
#include "skills/Skills.h"
#include "storage/Storage.h"

#include <algorithm>
#include <utility>

// Takes as many as it can out of this pile, and returns how many are still needed.
static int UseUp(Item& pile, const RecipePart& part, int needed)
{
    if (pile.type != part.type) return needed;
    const int used = std::min<int>(needed, pile.count);
    pile.count -= static_cast<std::uint16_t>(used);
    return needed - used;
}

static int UseUp(Container* container, const RecipePart& part, int needed)
{
    if (!container) return needed;
    for (Item& item : container->items) needed = UseUp(item, part, needed);
    std::erase_if(container->items, [](const Item& item) { return item.count == 0; });
    return needed;
}

// From the same places as FindUsableItems, and in the same order.
static void UseUp(const Reach& reach, const RecipePart& part)
{
    int needed = part.count;
    if (std::optional<Item>& hands = reach.equipment.hands)
    {
        needed = UseUp(*hands, part, needed);
        if (hands->count == 0) hands.reset();
    }
    for (int i = 0; i < int(WearSlot::Count); ++i) needed = UseUp(FindContainer(reach, {static_cast<WearSlot>(i)}), part, needed);
    for (vox::Entity container : FindContainersInReach(reach.scene, reach.player)) needed = UseUp(FindContainer(reach, {.world = container.Get<vox::Networked>().id}), part, needed);
    for (auto [entity, ground] : reach.scene.Each<GroundItem>())
    {
        if (!IsInReach(reach.player, entity)) continue;
        needed = UseUp(ground.item, part, needed);
        if (ground.item.count == 0) entity.Destroy();
    }
}

TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const CraftTask& task)
{
    const Recipe* recipe = scene.Get<Recipes>().Find(task.recipe);
    if (!recipe) return TaskResult::NotPossible;

    const auto& types = scene.Get<ItemTypes>();
    const Reach reach{scene, player, player.Get<Equipment>()};
    const std::optional<Item>& hands = reach.equipment.hands;
    if (!recipe->tool.empty() && !(hands && HasUse(types.Get(hands->type), recipe->tool))) return TaskResult::NotPossible; // near is not enough to work with it
    auto& skills = player.Get<Skills>();
    if (!FindMissing(types, *recipe, FindUsableItems(reach), skills, IsAtStation(reach, *recipe)).IsEmpty()) return TaskResult::Missing;

    for (const RecipePart& part : recipe->needs) UseUp(reach, part);
    for (const RecipePart& part : recipe->makes)
    {
        Item made = CreateItem(types, types.Get(part.type).id, static_cast<std::uint16_t>(part.count));
        GrabFrom(types, reach.equipment, made); // made keeps what had no room
        if (made.count > 0) DropAtFeet(scene, player, std::move(made));
    }
    if (recipe->skill) AddExperience(skills.list.at(*recipe->skill), recipe->experience);
    return TaskResult::Done;
}
