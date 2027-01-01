#include "crafting/Recipes.h"

#include "data/DataFile.h"
#include "needs/Needs.h"
#include "skills/SkillTypes.h"
#include "skills/Skills.h"
#include "storage/Storage.h"
#include "storage/StorageTypes.h"
#include "task/Task.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <stdexcept>

// Such as { "stick": 1, "rope": 2 }
static std::vector<RecipePart> ReadParts(const nlohmann::json& json, const ItemTypes& types)
{
    std::vector<RecipePart> parts;
    for (const auto& [id, count] : json.items())
    {
        parts.push_back({types.GetNumber(id), count.get<int>()}); // throws if there is no such item
        if (parts.back().count < 1) throw std::runtime_error("the count of \"" + id + "\" has to be at least 1");
    }
    if (parts.empty()) throw std::runtime_error("it needs something and makes something");
    return parts;
}

bool HasUse(const ItemType& type, const std::string& use)
{
    return std::find(type.uses.begin(), type.uses.end(), use) != type.uses.end();
}

static Recipe ReadRecipe(const std::string& id, const nlohmann::json& json, const ItemTypes& items, const StorageTypes& storages, const SkillTypes& skills)
{
    Recipe recipe;
    recipe.id = id;
    recipe.name = json.at("name").get<std::string>(); // "at" throws if it isn't there
    recipe.order = json.value("order", "Make " + recipe.name); // "value" takes the second one if it isn't there
    recipe.doing = json.value("doing", "Crafting");
    recipe.needs = ReadParts(json.at("needs"), items);
    recipe.tool = json.value("tool", "");
    recipe.station = json.value("station", "");
    if (json.contains("skill")) recipe.skill = skills.GetNumber(json.at("skill").get<std::string>()); // throws if there is no such skill
    recipe.level = json.value("level", 0);
    recipe.experience = json.value("experience", 0.0f);
    recipe.seconds = json.at("seconds").get<float>();
    recipe.makes = ReadParts(json.at("makes"), items);

    if (recipe.seconds <= 0) throw std::runtime_error("the seconds have to be more than 0");
    const auto isTool = [&](const ItemType& type) { return HasUse(type, recipe.tool); };
    if (!recipe.tool.empty() && std::none_of(items.GetAll().begin(), items.GetAll().end(), isTool)) // or a typo would make it impossible
        throw std::runtime_error("no item has the use \"" + recipe.tool + "\"");
    if (!recipe.station.empty() && !storages.FindStation(recipe.station)) throw std::runtime_error("there is no station \"" + recipe.station + "\"");
    if (recipe.level < 0 || recipe.level > maxLevel) throw std::runtime_error("the level has to be from 0 to " + std::to_string(maxLevel));
    if (recipe.experience < 0) throw std::runtime_error("the experience can't be less than 0");
    if (!recipe.skill && (recipe.level > 0 || recipe.experience > 0)) throw std::runtime_error("a level or experience needs a skill");
    return recipe;
}

Recipes::Recipes(const std::string& path, const ItemTypes& items, const StorageTypes& storages, const SkillTypes& skills)
{
    m_Hash = ReadDataFile(path, [&](const std::string& id, const nlohmann::json& json) { m_Recipes.push_back(ReadRecipe(id, json, items, storages, skills)); });
}

float GetSeconds(vox::Scene& scene, const Skills& skills, const Moods& moods, const CraftTask& task)
{
    const Recipe* recipe = scene.Get<Recipes>().Find(task.recipe);
    if (!recipe) return 0; // from the network it can be any number. FinishTask says no to it
    const float withSkill = recipe->seconds * (recipe->skill ? GetWorkTime(skills.GetLevel(*recipe->skill)) : 1);
    return withSkill / GetEffects(scene, moods).working;
}

static void AddItems(std::vector<const Item*>& usable, const Container* container)
{
    if (!container) return;
    for (const Item& item : container->items) usable.push_back(&item);
}

std::vector<const Item*> FindUsableItems(const Reach& reach)
{
    std::vector<const Item*> usable;
    if (reach.equipment.hands) usable.push_back(&*reach.equipment.hands);
    for (int i = 0; i < int(WearSlot::Count); ++i) AddItems(usable, FindContainer(reach, {static_cast<WearSlot>(i)})); // not the clothes themselves
    for (vox::Entity container : FindContainersInReach(reach.scene, reach.player)) AddItems(usable, FindContainer(reach, {.world = container.Get<vox::Networked>().id}));
    for (auto [entity, ground] : reach.scene.Each<GroundItem>())
        if (IsInReach(reach.player, entity)) usable.push_back(&ground.item);
    return usable;
}

static int Count(const std::vector<const Item*>& usable, std::uint16_t type)
{
    int count = 0;
    for (const Item* item : usable)
        if (item->type == type) count += item->count;
    return count;
}

bool IsAtStation(const Reach& reach, const Recipe& recipe)
{
    return recipe.station.empty() || IsStationInReach(reach.scene, reach.player, recipe.station);
}

MissingParts FindMissing(const ItemTypes& types, const Recipe& recipe, const std::vector<const Item*>& usable, const Skills& skills, bool atStation)
{
    MissingParts missing;
    missing.station = !atStation;
    missing.level = recipe.skill && skills.GetLevel(*recipe.skill) < recipe.level;
    for (const RecipePart& part : recipe.needs)
    {
        const int count = Count(usable, part.type);
        missing.has.push_back(count);
        if (count < part.count) missing.needs.push_back({part.type, part.count - count});
    }

    const auto isTool = [&](const Item* item) { return HasUse(types.Get(item->type), recipe.tool); };
    missing.tool = !recipe.tool.empty() && std::none_of(usable.begin(), usable.end(), isTool);
    return missing;
}
