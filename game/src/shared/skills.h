#pragma once
#include <entt/entt.hpp>
#include <string>
#include <vector>

// What a player gets better at by doing it. The list comes from assets/data/skills.json.

const int maxLevel = 7;
// To get from each level to the next, the same for every skill. A tree gives about 35, and planks from one log 25.
const float levelExperience[maxLevel] = {300, 900, 2100, 4500, 9000, 16500, 30000};

struct SkillType {
    std::string id, name;
    std::string group; // such as "Combat": its column in the skills window
    std::vector<std::string> about; // lines for the interface
};

// The place of a skill in the list.
enum class SkillId : int {};

void loadSkills(); // before anything else here. Throws if there is a mistake in the file
int skillCount();
const SkillType& typeOf(SkillId id);
SkillId findSkill(const std::string& id); // throws if there is no such skill
SkillId strengthSkill();                  // these six are the only ones that our code itself knows
SkillId perceptionSkill();
SkillId fitnessSkill();
SkillId runningSkill();
SkillId nimbleSkill();
SkillId maintenanceSkill();

// On every player.
struct Skills {
    struct Skill {
        int level = 0;
        float experience = 0; // since the last level
    };
    std::vector<Skill> list = std::vector<Skill>(skillCount()); // in the order of SkillId
    const Skill& operator[](SkillId id) const { return list[int(id)]; }
};

// Goes from 1 at level 0 to this number at the highest level, such as 1.25 for a quarter faster.
float withSkill(const entt::registry& registry, entt::entity player, SkillId id, float highest);

void applyStrength(entt::registry& registry, entt::entity player); // the level of strength decides what he can carry

// The one way to get better, for every skill. Returns true if the level went up.
bool addExperience(entt::registry& registry, entt::entity player, SkillId id, float amount);
