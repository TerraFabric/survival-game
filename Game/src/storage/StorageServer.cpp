#include "ServerWorld.h"
#include "items/Containers.h"
#include "items/ItemTypes.h"
#include "player/Player.h"
#include "storage/Storage.h"
#include "storage/StorageTypes.h"

#include <utility>

// Component of a player: which container he sees now
struct LooksInto
{
    vox::NetworkId id = 0; // 0: none
    vox::Bytes sent;       // the last ContainerMessage, to see if something is different now
};

// It can be any number. SendContainers looks if there is such a container, and if he is near.
static void ReceiveLookInto(vox::Scene& scene, vox::ClientId id, const LookIntoMessage& message)
{
    if (auto player = FindPlayer(scene, id); player.IsValid()) player.Get<LooksInto>() = {message.id};
}

// System: everyone hears what is in the container that he looks into, and nobody else.
static void SendContainers(vox::Scene& scene, vox::Server& server)
{
    for (auto [entity, player, looks] : scene.Each<Player, LooksInto>())
    {
        const Container* container = looks.id == 0 ? nullptr : FindContainerInReach(scene, entity, looks.id);
        if (!container)
        {
            looks.sent.clear(); // if he comes back, he needs all of it again
            continue;
        }
        const ContainerMessage message{looks.id, *container};
        vox::Bytes bytes = vox::ToBytes(message);
        if (bytes == looks.sent) continue;
        server.Send(player.id, message);
        looks.sent = std::move(bytes);
    }
}

static void CreateStorage(vox::Scene& scene, const std::string& id, glm::vec3 position, const std::vector<Item>& items)
{
    const auto& types = scene.Get<StorageTypes>();
    const std::uint16_t number = types.GetNumber(id);
    const StorageType& type = types.Get(number);

    auto entity = scene.CreateEntity();
    entity.Get<vox::Transform>().localPosition = position;
    auto& storage = entity.Add<Storage>(number, Container{type.holds});
    for (const Item& item : items) Store(scene.Get<ItemTypes>(), storage.container, item);
    AddCollider(entity, type);
    entity.Add<vox::Networked>();
}

void AddStorageToServer(ServerWorld& world)
{
    world.replication.Register<Storage>();
    world.server.OnJoin([&world](vox::ClientId id) { FindPlayer(world.scene, id).Add<LooksInto>(); }); // after the one in PlayerServer.cpp, which creates him
    world.server.On<LookIntoMessage>([&world](vox::ClientId id, const LookIntoMessage& message) { ReceiveLookInto(world.scene, id, message); });

    world.scene.AddSystem([&world](vox::Scene& scene, float) { SendContainers(scene, world.server); });

    // Until there are houses.
    const auto& types = world.scene.Get<ItemTypes>();
    CreateStorage(world.scene, "crate", {6, 0, 2}, {CreateItem(types, "nails", 200), CreateItem(types, "axe")});
    CreateStorage(world.scene, "wardrobe", {7.5f, 0, 2}, {CreateItem(types, "jeans"), CreateItem(types, "jeans"), CreateItem(types, "backpack")});
    CreateStorage(world.scene, "workbench", {9.5f, 0, 2}, {});
}
