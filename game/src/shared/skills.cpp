#include "skills.h"
#include "data_file.h"
#include "items.h"
#include <stdexcept>

static std::vector<SkillType> types; // in the order of the file
static SkillId strength, perception;

static SkillType readType(Entry& entry) {
    SkillType type;
    type.id = entry.id;
    type.name = entry.text("name");
    type.about = entry.texts("about");
    const Json& levels = entry.get("levels", Json::List);
    for (const Json& value : levels.values) type.levels.push_back(float(entry.count("levels", value)));
    if (int(type.levels.size()) != maxLevel) entry.fail("\"levels\" should have " + std::to_string(maxLevel) + " numbers", levels.line);
    return type;
}

void loadSkills() {
    types.clear();
    readDataFile("skills.json", [](Entry& entry) { types.push_back(readType(entry)); });
    strength = findSkill("strength");
    perception = findSkill("perception");
}

int skillCount() { return int(types.size()); }
const SkillType& typeOf(SkillId id) { return types[int(id)]; }
SkillId strengthSkill() { return strength; }
SkillId perceptionSkill() { return perception; }

SkillId findSkill(const std::string& id) {
    for (int i = 0; i < skillCount(); ++i)
        if (types[i].id == id) return SkillId(i);
    throw std::runtime_error("There is no skill \"" + id + "\" in skills.json");
}

// Every level of strength adds a fifth: hands for a second log at level 5, and for a third one at level 10.
void applyStrength(entt::registry& registry, entt::entity player) {
    registry.get<Carrier>(player).strength = 1 + 0.2f * float(registry.get<Skills>(player)[strength].level);
}

bool addExperience(entt::registry& registry, entt::entity player, SkillId id, float amount) {
    Skills::Skill& skill = registry.get<Skills>(player).list[int(id)];
    const std::vector<float>& levels = typeOf(id).levels;
    int before = skill.level;
    skill.experience += amount;
    while (skill.level < maxLevel && skill.experience >= levels[skill.level]) skill.experience -= levels[skill.level++];
    if (skill.level == maxLevel) skill.experience = 0;
    if (id == strength) applyStrength(registry, player);
    return skill.level > before;
}
