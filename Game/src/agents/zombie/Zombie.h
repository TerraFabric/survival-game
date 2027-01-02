#pragma once
#include <cstdint>

#include <vox/scene/Scene.h>

class ServerWorld;

// What the server and the game both know about a zombie: the component, and one function for each side.

struct Zombie
{
    std::uint32_t kind = 0;

    static constexpr const char* name = "Zombie";
    void Fields(auto& fields) { fields(kind); }
};
void AddZombiesToServer(ServerWorld& world);
void AddZombiesToClient(vox::Scene& scene);