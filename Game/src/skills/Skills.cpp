#include "skills/Skills.h"

static constexpr float shortestWorkTime = 0.5f; // at the highest level
static constexpr float normalInHands = 29;      // kg, so two logs, for someone of normal strength
static constexpr float strongerWithLevel = 3;   // kg, a plank. So one log at level 0 and three at level 10
static constexpr float normalRunning = 45;      // seconds, for someone of normal fitness
static constexpr float longerWithLevel = 3;     // seconds. So 30 at level 0 and 60 at level 10

float GetWorkTime(int level)
{
    return 1 - (1 - shortestWorkTime) * static_cast<float>(level) / maxLevel;
}

float GetMaxWeightInHands(int strength)
{
    return normalInHands + strongerWithLevel * static_cast<float>(strength - normalLevel);
}

float GetSecondsOfRunning(int fitness)
{
    return normalRunning + longerWithLevel * static_cast<float>(fitness - normalLevel);
}

Sight GetSight(int perception)
{
    const float more = static_cast<float>(perception - normalLevel); // from -5 to 5
    return {
        .angle = glm::radians(160 + 6 * more), // 130 degrees at level 0 and 190 at level 10
        .elsewhere = 0.8f + 0.01f * more,      // 75 and 85 %
    };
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
