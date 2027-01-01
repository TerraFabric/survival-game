#include "skills/Skills.h"

static constexpr float shortestWorkTime = 0.5f; // at the highest level

float GetWorkTime(int level)
{
    return 1 - (1 - shortestWorkTime) * static_cast<float>(level) / maxLevel;
}

void AddExperience(Skill& skill, float amount)
{
    skill.experience += amount;
    while (skill.level < maxLevel && skill.experience >= experienceForNextLevel[skill.level])
    {
        skill.experience -= experienceForNextLevel[skill.level];
        ++skill.level;
    }
    if (skill.level == maxLevel) skill.experience = 0; // there is nothing more to reach
}
