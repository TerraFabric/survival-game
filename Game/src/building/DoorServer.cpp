#include "building/Door.h"

#include "ServerWorld.h"
#include "building/Building.h"
#include "player/Player.h"
#include "storage/Storage.h"

static void SetDoor(vox::Scene& scene, vox::ClientId id, const SetDoorMessage& message)
{
    const vox::Entity wall = FindThing(scene, message.wall);
    if (!HasDoor(scene, wall) || !IsInReach(FindPlayer(scene, id), wall)) return;
    if (!message.isOpen && !IsDoorwayFree(scene, wall)) return; // his game says it, before he can ask
    wall.Get<Building>().isOpen = message.isOpen;
    UpdateColliders(scene, wall);
}

void AddDoorsToServer(ServerWorld& world)
{
    world.server.On<SetDoorMessage>([&world](vox::ClientId id, const SetDoorMessage& message) { SetDoor(world.scene, id, message); });
}
