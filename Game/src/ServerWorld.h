#pragma once

#include <vox/network/Server.h>
#include <vox/network/Replication.h>
#include <vox/scene/Scene.h>

class ItemTypes;

// The real world. What the players see is only a copy of it.
// It runs in server.exe, or inside of the game to play alone.
class ServerWorld
{
public:
    ServerWorld(const vox::ServerConfig& config, const ItemTypes& itemTypes); // throws if the port is taken

    void Update(float seconds); // call it often. It does as many ticks as fit into the time

    vox::Scene scene;
    vox::Server server;
    vox::ServerReplication replication;

private:
    float m_Waiting = 0; // seconds that were too short for a tick
};
