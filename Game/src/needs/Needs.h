#pragma once

#include <vox/scene/Scene.h>

#include <vector>

class ServerWorld;
struct Meal;

// Hunger and thirst of a player:
//
//     SERVER, NeedServer.cpp                       CLIENT, NeedSignsClient.cpp
//     UpdateNeeds: each need gets worse.
//     Eat, after an EatTask: some get better.
//     SendMoods: if one of them reached
//       another level
//       MoodsMessage                   ------->    ReceiveMoods: keeps them, and a sign shakes if it got worse
//                                                  DrawNeedSigns: a sign for each one that is above 0
//
// The game only gets to know the levels, and only those of our own player.

// Component of each player on the server.
struct Needs
{
    std::vector<float> list; // in the order of NeedTypes. From 0 to worstNeed
};

struct MoodsMessage
{
    static constexpr const char* name = "MoodsMessage";
    std::vector<int> levels; // one for each need, see GetMoodLevel
    void Fields(auto& fields) { fields(levels); }
};

void Eat(vox::Entity player, const Meal& meal); // on the server, when he is done with it

void AddNeedsToServer(ServerWorld& world); // after the players
