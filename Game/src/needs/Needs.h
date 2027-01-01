#pragma once

#include <vector>

class ServerWorld;

// Hunger and thirst of a player:
//
//     SERVER, NeedServer.cpp                       CLIENT, NeedSignsClient.cpp
//     UpdateNeeds: each need gets worse.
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

void AddNeedsToServer(ServerWorld& world); // after the players
