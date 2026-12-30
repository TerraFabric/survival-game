#include "ServerWorld.h"

#include "GameConfig.h"
#include "map/Map.h"
#include "player/Player.h"

#include <algorithm>

ServerWorld::ServerWorld(const vox::ServerConfig& config)
    : server(config), replication(scene, server)
{
    // Each part of the game adds itself here.
    AddPlayersToServer(*this);

    BuildMap(scene);
}

void ServerWorld::Update(float seconds)
{
    // After a long pause we don't catch up on everything, or the server would fall behind even more.
    m_Waiting = std::min(m_Waiting + seconds, 0.25f);

    for (; m_Waiting >= tickSeconds; m_Waiting -= tickSeconds)
    {
        server.Update();           // what the players want
        scene.Update(tickSeconds); // what happens, and the answer to the players
        replication.Update(tickSeconds); // tells the players what is different now
    }
}
