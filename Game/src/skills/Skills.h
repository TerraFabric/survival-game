#pragma once

#include <vox/scene/Scene.h>

#include <array>
#include <cstdint>
#include <vector>

class ServerWorld;

// How good a player is at something. He gets experience when he does it, and enough of it is a new level:
//
//     SERVER                                       CLIENT, SkillClient.cpp
//     FinishTask, CraftServer.cpp: a recipe
//       is done, and calls AddExperience
//     SendSkills: if something changed
//       SkillsMessage                  ------->    ReceiveSkills: keeps them, and says it
//                                                  if he reached a new level
//
// Strength, fitness and perception are trained by TrainByMoving in SkillServer.cpp instead. Nobody else gets to know his skills.

inline constexpr int maxLevel = 10;
inline constexpr int normalLevel = 5; // of skills of the body, such as strength: below it is a weakness, and above it an advantage. Others, such as carpentry, start at 0

// From each level to the next one. The first is from level 0 to 1, and making planks out of a log gives 25.
inline constexpr std::array<float, maxLevel> experienceForNextLevel = {300, 600, 1200, 2100, 3500, 5500, 8000, 11000, 14000, 17100};

struct Skill
{
    int level = 0;
    float experience = 0; // since he reached this level
    void Fields(auto& fields) { fields(level, experience); }
};

// On the server a component of each player. In the game data of the scene, only about our own player.
struct Skills
{
    std::vector<Skill> list; // in the order of SkillTypes. In the game it is empty until the server has sent them

    int GetLevel(std::uint16_t skill) const { return skill < list.size() ? list[skill].level : 0; }
};

struct SkillsMessage
{
    static constexpr const char* name = "SkillsMessage";
    std::vector<Skill> skills;
    void Fields(auto& fields) { fields(skills); }
};

// Multiply the time of some work with it: 1 at level 0, and half as long at the highest level.
float GetWorkTime(int level);

float GetMaxWeightInHands(int strength); // kg of something bulky
float GetSecondsOfRunning(int fitness);  // with full breath and empty hands

// How well someone sees
struct Sight
{
    float angle = 0;     // in front of him, in radians. Near its edges he sees less and less
    float elsewhere = 0; // how bright the rest is in his picture, from 0 to 1
};
Sight GetSight(int perception);

void AddExperience(Skill& skill, float amount); // may also raise the level, or several

void AddSkillsToServer(ServerWorld& world); // after the players and the tasks
void AddSkillsToClient(vox::Scene& scene);  // the scene needs a vox::Client
