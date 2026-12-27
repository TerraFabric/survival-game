#pragma once
#include <entt/entt.hpp>
#include <string>
#include <vector>

// What a player gets better at by doing it. The list comes from assets/data/skills.json.

const int maxLevel = 10; // everyone starts at 0

struct SkillType {
    std::string id, name;
    std::vector<std::string> about; // lines for the interface
    std::vector<float> levels;      // the experience to get from each level to the next
};

// The place of a skill in the list.
enum class SkillId : int {};

void loadSkills(); // before anything else here. Throws if there is a mistake in the file
int skillCount();
const SkillType& typeOf(SkillId id);
SkillId findSkill(const std::string& id); // throws if there is no such skill
SkillId strengthSkill();                  // these two are the only ones that our code itself knows
SkillId perceptionSkill();

// On every player.
struct Skills {
    struct Skill {
        int level = 0;
        float experience = 0; // since the last level
    };
    std::vector<Skill> list = std::vector<Skill>(skillCount()); // in the order of SkillId
    const Skill& operator[](SkillId id) const { return list[int(id)]; }
};

void applyStrength(entt::registry& registry, entt::entity player); // the level of strength decides what he can carry

// The one way to get better, for every skill. Returns true if the level went up.
bool addExperience(entt::registry& registry, entt::entity player, SkillId id, float amount);
