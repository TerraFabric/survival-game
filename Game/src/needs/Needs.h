#pragma once

#include "needs/NeedTypes.h"

#include <vox/scene/Scene.h>

#include <vector>

class ServerWorld;
struct DrinkTask;
struct Meal;
enum class TaskResult;

// Hunger, thirst and sadness of a player:
//
//     SERVER, NeedServer.cpp                       CLIENT, NeedSignsClient.cpp
//     UpdateNeeds: each need gets worse or
//       better with time, and by his moods.
//     Eat, after an EatTask or a DrinkTask:
//       some get better.
//     UpdateMoods: if one of them reached
//       another level
//       MoodsMessage                   ------->    ReceiveMoods: keeps them, and a sign shakes if it got worse
//                                                  DrawNeedSigns: a sign for each one that is above 0
//
// The game only gets to know the levels, and only those of our own player.
// That is enough for what they do, see GetEffects: both sides calculate it from the same levels.

// Component of each player on the server.
struct Needs
{
    std::vector<float> list; // in the order of NeedTypes. From 0 to worstNeed
};

// On the server a component of each player. In the game data of the scene, only about our own player.
struct Moods
{
    std::vector<int> levels; // one for each need, see GetMoodLevel. Empty until the first message
};

struct MoodsMessage
{
    static constexpr const char* name = "MoodsMessage";
    std::vector<int> levels;
    void Fields(auto& fields) { fields(levels); }
};

MoodEffects GetEffects(vox::Scene& scene, const Moods& moods); // of all his moods together

void Eat(vox::Entity player, const Meal& meal); // on the server, when he is done with it. Or drink
TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const DrinkTask& task);

void AddNeedsToServer(ServerWorld& world); // after the players
