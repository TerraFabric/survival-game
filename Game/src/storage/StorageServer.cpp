#include "ServerWorld.h"
#include "items/Containers.h"
#include "items/ItemTypes.h"
#include "player/Player.h"
#include "storage/Carry.h"
#include "storage/Storage.h"
#include "storage/StorageTypes.h"

#include <map>
#include <utility>

// Component of a player: the last ContainerMessage for each container in his reach, to see if something is different now
struct SentContainers
{
    std::map<vox::NetworkId, vox::Bytes> messages;
};

// System: everyone hears what is in the containers that he can reach, and in no others.
static void SendContainers(vox::Scene& scene, vox::Server& server)
{
    for (auto [entity, player, sent] : scene.Each<Player, SentContainers>())
    {
        std::map<vox::NetworkId, vox::Bytes> messages; // without those that he left, so he gets all of it again if he comes back
        for (vox::Entity thing : FindContainersInReach(scene, entity))
        {
            const vox::NetworkId id = thing.Get<vox::Networked>().id;
            if (id == 0) continue; // it is new, and the games don't have it yet. In the next tick they do
            const ContainerMessage message{id, *FindContainerInReach(scene, entity, id)};
            vox::Bytes bytes = vox::ToBytes(message);
            const auto last = sent.messages.find(id);
            if (last == sent.messages.end() || last->second != bytes) server.Send(player.id, message);
            messages[id] = std::move(bytes);
        }
        sent.messages = std::move(messages);
    }
}

static void CreateStorage(vox::Scene& scene, const std::string& id, glm::vec3 position, const std::vector<Item>& items)
{
    const auto& types = scene.Get<StorageTypes>();
    const std::uint16_t number = types.GetNumber(id);
    const StorageType& type = types.Get(number);

    auto entity = scene.CreateEntity();
    entity.Get<vox::Transform>().localPosition = position;
    auto& storage = entity.Add<Storage>(number);
    if (type.holds > 0) storage.container = Container{type.holds};
    for (const Item& item : items) Store(scene.Get<ItemTypes>(), *storage.container, item);
    AddCollider(entity, type);
    entity.Add<vox::Networked>();
}

void AddStorageToServer(ServerWorld& world)
{
    world.replication.Register<Storage>();
    world.server.OnJoin([&world](vox::ClientId id) { FindPlayer(world.scene, id).Add<SentContainers>(); }); // after the one in PlayerServer.cpp, which creates him

    world.scene.AddSystem("SendContainers", [&world](vox::Scene& scene, float) { SendContainers(scene, world.server); });

    AddCarryToServer(world);

    // Until there are houses.
    const auto& types = world.scene.Get<ItemTypes>();
    CreateStorage(world.scene, "crate", {6, 0, 2}, {CreateItem(types, "nails", 200), CreateItem(types, "axe")});
    CreateStorage(world.scene, "wardrobe", {7.5f, 0, 2}, {CreateItem(types, "jeans"), CreateItem(types, "jeans"), CreateItem(types, "backpack")});
    CreateStorage(world.scene, "workbench", {9.5f, 0, 2}, {});
    CreateStorage(world.scene, "well", {13, 0, 2}, {});
}
