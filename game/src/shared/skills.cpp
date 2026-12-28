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
    type.group = entry.text("group");
    type.about = entry.texts("about");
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

// Three times as much at the highest level: hands for a second log at level 4, and for a third one at level 7.
void applyStrength(entt::registry& registry, entt::entity player) {
    registry.get<Carrier>(player).strength = 1 + 2.0f * float(registry.get<Skills>(player)[strength].level) / maxLevel;
}

bool addExperience(entt::registry& registry, entt::entity player, SkillId id, float amount) {
    Skills::Skill& skill = registry.get<Skills>(player).list[int(id)];
    int before = skill.level;
    skill.experience += amount;
    while (skill.level < maxLevel && skill.experience >= levelExperience[skill.level]) skill.experience -= levelExperience[skill.level++];
    if (skill.level == maxLevel) skill.experience = 0;
    if (id == strength) applyStrength(registry, player);
    return skill.level > before;
}
