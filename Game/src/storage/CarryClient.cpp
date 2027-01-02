#include "storage/Carry.h"

#include "items/ItemClient.h"
#include "player/Player.h"
#include "task/TaskClient.h"

#include <vox/network/Client.h>
#include <vox/network/Replication.h>
#include <vox/physics/Collision.h>
#include <vox/scene/Components.h>

#include <deque>
#include <utility>

// Component, only in the game: we have changed how it looks, because someone carries it
struct ShownCarried
{
};

static void StartCarrying(vox::Entity furniture)
{
    furniture.Add<ShownCarried>();
    if (!IsPushed(furniture)) furniture.Remove<vox::Collider>(); // or he would push himself away
}

static void StopCarrying(vox::Scene& scene, vox::Entity furniture)
{
    furniture.Remove<ShownCarried>();
    if (!furniture.Has<vox::Collider>()) AddCollider(furniture, GetStorageType(scene, furniture));
    furniture.SetEnabled<vox::MeshRenderer>(true); // it may be off, see SightClient.cpp
    auto& renderer = furniture.Get<vox::MeshRenderer>();
    renderer.color.a = 1;
    renderer.hiddenColor = glm::vec4(0);
    renderer.keepsBrightness = false;
}

// System: the replication says who carries it. It follows him in our own picture, where he is a bit ahead of the server.
static void ShowCarried(vox::Scene& scene, float)
{
    for (auto [entity, storage] : scene.Each<Storage>())
    {
        vox::Entity furniture = entity;
        if (!furniture.Has<vox::MeshRenderer>()) continue; // it is new
        if (furniture.Has<CarriedBy>() != furniture.Has<ShownCarried>())
            furniture.Has<CarriedBy>() ? StartCarrying(furniture) : StopCarrying(scene, furniture);
        if (!furniture.Has<CarriedBy>()) continue;

        const vox::Entity player = FindPlayer(scene, furniture.Get<CarriedBy>().player);
        if (!player.IsValid()) continue;
        furniture.Get<vox::Transform>() = GetCarriedPlace(scene, furniture, player.Get<vox::Transform>());
        if (IsPushed(furniture)) continue; // it stands on the ground as always
        auto& renderer = furniture.Get<vox::MeshRenderer>();
        renderer.hiddenColor = player.Get<vox::MeshRenderer>().hiddenColor; // one shape together with him
        renderer.keepsBrightness = player.Get<vox::MeshRenderer>().keepsBrightness;
    }
}

void OrderPickUp(vox::Scene& scene, vox::Entity furniture)
{
    const vox::NetworkId id = furniture.Get<vox::Networked>().id;
    std::deque<Task> tasks = GetTasksToFreeHands(scene);
    if (!IsInReach(FindOwnPlayer(scene), furniture)) tasks.push_front(WalkToTask{id});
    tasks.push_back(PickUpTask{id});
    ReplaceTasks(scene, std::move(tasks));
}

void OrderPutDown(vox::Scene& scene, glm::vec2 position, float angle)
{
    WalkToTask walk;
    walk.place = glm::vec3(position.x, 0, position.y);
    ReplaceTasks(scene, {walk, PutDownTask{position, angle}});
}

void AddCarryToClient(vox::Scene& scene)
{
    scene.Get<vox::ClientReplication>().Register<CarriedBy>();
    scene.AddSystem("ShowCarried", ShowCarried);
}
