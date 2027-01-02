#include "ServerWorld.h"

#include "GameConfig.h"
#include "building/Building.h"
#include "map/Map.h"
#include "needs/Needs.h"
#include "player/Player.h"
#include "agents/zombie/Zombie.h"
#include "items/Item.h"
#include "items/ItemTypes.h"
#include "skills/Skills.h"
#include "storage/Storage.h"
#include "task/Task.h"

#include <algorithm>

ServerWorld::ServerWorld(const vox::ServerConfig& config, const GameData& data)
    : server(config), replication(scene, server)
{
    scene.Add<ItemTypes>(data.itemTypes);
    scene.Add<StorageTypes>(data.storageTypes);
    scene.Add<SkillTypes>(data.skillTypes);
    scene.Add<NeedTypes>(data.needTypes);
    scene.Add<Recipes>(data.recipes);
    scene.Add<BuildingTypes>(data.buildingTypes);

    // Each part of the game adds itself here.
    AddPlayersToServer(*this);
    AddZombiesToServer(*this); // after the players, so they see where he is now
    AddTasksToServer(*this); // after the players, so he is where his last steps brought him
    AddSkillsToServer(*this);
    AddNeedsToServer(*this);
    AddItemsToServer(*this);
    AddStorageToServer(*this);
    AddBuildingToServer(*this);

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
