#include "professions.h"
#include "data_file.h"
#include "knowledge.h"
#include <exception>

static std::vector<ProfessionType> types; // in the order of the file

static ProfessionType readType(Entry& entry) {
    ProfessionType type;
    type.id = entry.id;
    type.name = entry.text("name");
    type.about = entry.text("about");
    for (const std::string& item : entry.texts("wears")) {
        try {
            type.wears.push_back(findItem(item));
        } catch (const std::exception& error) {
            entry.fail(error.what());
        }
        if (!typeOf(type.wears.back()).wear) entry.fail("nobody can wear \"" + item + "\"");
    }
    if (!entry.has("skills")) return type;
    const Json& skills = entry.get("skills", Json::Object);
    for (size_t i = 0; i < skills.names.size(); ++i) {
        const int level = entry.count(skills.names[i], skills.values[i]);
        if (level > maxLevel) entry.fail("the highest level is " + std::to_string(maxLevel), skills.values[i].line);
        try {
            type.skills.push_back({findSkill(skills.names[i]), level});
        } catch (const std::exception& error) {
            entry.fail(error.what(), skills.values[i].line);
        }
    }
    return type;
}

void loadProfessions() {
    types.clear();
    readDataFile("professions.json", [](Entry& entry) { types.push_back(readType(entry)); });
}

int professionCount() { return int(types.size()); }
const ProfessionType& typeOf(ProfessionId id) { return types[int(id)]; }

void startAs(entt::registry& registry, entt::entity player, ProfessionId id) {
    registry.get<Profession>(player).id = id;
    for (const ProfessionType::Start& start : typeOf(id).skills) {
        Skills::Skill& skill = registry.get<Skills>(player).list[int(start.skill)];
        if (skill.level < start.level) skill = {start.level, 0};
    }
    applyStrength(registry, player);
    for (ItemId clothes : typeOf(id).wears) {
        const entt::entity item = addItem(registry, clothes, 1);
        const bool isFree = wornOn(registry, player, *typeOf(clothes).wear) == entt::null;
        if (isFree && roomToWear(registry, player, item).count > 0) wear(registry, player, item);
        else registry.destroy(item);
    }
    learnFromSkills(registry, player);
}
