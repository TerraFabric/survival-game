#include "knowledge.h"
#include "building.h"
#include "crafting.h"
#include <algorithm>
#include <stdexcept>

static std::vector<const Work*> works; // all recipes and buildings

static const Work* findWork(const std::string& id) {
    for (const Work* work : works)
        if (work->id == id) return work;
    return nullptr;
}

static bool isTaught(const std::string& id) {
    for (int i = 0; i < itemTypeCount(); ++i) {
        const std::vector<std::string>& teaches = typeOf(ItemId(i)).teaches;
        if (std::find(teaches.begin(), teaches.end(), id) != teaches.end()) return true;
    }
    return false;
}

void loadKnowledge() {
    works.clear();
    auto add = [](const Work& work) {
        if (findWork(work.id)) throw std::runtime_error("recipes.json and buildings.json both have \"" + work.id + "\". Give one another id");
        works.push_back(&work);
    };
    for (const Recipe& recipe : allRecipes()) add(recipe);
    for (int i = 0; i < buildingTypeCount(); ++i) add(typeOf(BuildingId(i)));

    for (int i = 0; i < itemTypeCount(); ++i)
        for (const std::string& id : typeOf(ItemId(i)).teaches) {
            const std::string start = "items.json, \"" + typeOf(ItemId(i)).id + "\": it teaches \"" + id + "\", but ";
            const Work* work = findWork(id);
            if (!work) throw std::runtime_error(start + "no recipe or building has that id");
            if (!work->learn.reading) throw std::runtime_error(start + "the \"learn\" of that doesn't have \"reading\": true");
        }

    for (const Work* work : works) {
        if (work->learn.reading && !isTaught(work->id))
            throw std::runtime_error("\"" + work->id + "\" is learned by reading, but no item in items.json teaches it");
        // You only get better by doing, so every skill needs something to begin with.
        auto isFirst = [&](const Work* other) {
            return other->skill == work->skill && other->level == 0 && (other->learn.fromStart || other->learn.reading);
        };
        if (work->skill && work->learn.isPossible() && std::none_of(works.begin(), works.end(), isFirst))
            throw std::runtime_error(typeOf(*work->skill).name + " needs a recipe or building at level 0 that is known from the start or"
                                     " learned by reading, or nobody could begin with it");
    }
}

bool canBeLearned(const std::string& id) {
    const Work* work = findWork(id);
    return work && work->learn.isPossible();
}

bool knows(const entt::registry& registry, entt::entity player, const Work& work) {
    const Known* known = registry.try_get<Known>(player);
    return known && known->ids.contains(work.id);
}

bool teachesSomethingNew(const entt::registry& registry, entt::entity player, ItemId item) {
    const Known* known = registry.try_get<Known>(player);
    const std::vector<std::string>& teaches = typeOf(item).teaches;
    return known && std::any_of(teaches.begin(), teaches.end(), [&](const std::string& id) { return !known->ids.contains(id); });
}

float readingSeconds(ItemId item) { return 3 * float(typeOf(item).teaches.size()); }

void learnFromSkills(entt::registry& registry, entt::entity player) {
    const Skills& skills = registry.get<Skills>(player);
    for (const Work* work : works)
        if (work->learn.fromStart || (work->learn.level > 0 && skills[*work->skill].level >= work->learn.level))
            registry.get<Known>(player).ids.insert(work->id);
}

bool gainExperience(entt::registry& registry, entt::entity player, SkillId skill, float amount) {
    if (!addExperience(registry, player, skill, amount)) return false;
    learnFromSkills(registry, player);
    return true;
}

void learnFromReading(entt::registry& registry, entt::entity player, ItemId item) {
    const std::vector<std::string>& teaches = typeOf(item).teaches;
    registry.get<Known>(player).ids.insert(teaches.begin(), teaches.end());
}

std::string workName(const std::string& id) {
    const Work* work = findWork(id);
    return work ? work->name : id;
}
