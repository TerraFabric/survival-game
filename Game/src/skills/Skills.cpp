#include "skills/Skills.h"

static constexpr float shortestWorkTime = 0.5f; // at the highest level
static constexpr float weakestInHands = 14;     // kg, so a log or 4 planks
static constexpr float strongerWithLevel = 3;   // kg, a plank. So two logs at level 5 and three at level 10
static constexpr float shortestRunning = 30;    // seconds
static constexpr float longerWithLevel = 3;     // seconds. So twice as long at level 10

float GetWorkTime(int level)
{
    return 1 - (1 - shortestWorkTime) * static_cast<float>(level) / maxLevel;
}

float GetMaxWeightInHands(int strength)
{
    return weakestInHands + strongerWithLevel * static_cast<float>(strength);
}

float GetSecondsOfRunning(int fitness)
{
    return shortestRunning + longerWithLevel * static_cast<float>(fitness);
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
