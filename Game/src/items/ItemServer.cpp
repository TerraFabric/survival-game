#include "items/ItemServer.h"

#include "ServerWorld.h"
#include "items/Equipment.h"
#include "items/ItemTypes.h"
#include "needs/Needs.h"
#include "player/Player.h"
#include "storage/Storage.h"

#include <vox/physics/Collision.h>

#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <limits>
#include <utility>
#include <vector>

static constexpr float dropDistance = 0.8f; // from the middle of the player. Closer, and he would hide it
static constexpr float dropRadius = 0.2f;   // this much around it has to be free, so nothing lands in a wall
static constexpr int dropDirections = 8;
static constexpr int highestPile = 8; // of something bulky, such as planks

// Component: the last EquipmentMessage of a player, to see if something is different now.
struct SentEquipment
{
    vox::Bytes bytes;
};

static void AddEquipment(vox::Scene& scene, vox::ClientId id)
{
    auto player = FindPlayer(scene, id);
    player.Add<Equipment>(CreateStartEquipment(scene.Get<ItemTypes>()));
    player.Add<HeldItem>();
    player.Add<SentEquipment>();
}

// System: tells each player what he has, but only if it changed. What he holds goes to everyone, with the replication.
static void SendEquipment(vox::Scene& scene, vox::Server& server)
{
    for (auto [entity, player, equipment, held, sent] : scene.Each<Player, Equipment, HeldItem, SentEquipment>())
    {
        held.item = equipment.hands;

        const EquipmentMessage message{equipment};
        vox::Bytes bytes = vox::ToBytes(message);
        if (bytes == sent.bytes) continue;
        server.Send(player.id, message);
        sent.bytes = std::move(bytes);
    }
}

static void CreateGroundItem(vox::Scene& scene, Item item, glm::vec3 position)
{
    auto entity = scene.CreateEntity();
    entity.Get<vox::Transform>().localPosition = position;
    entity.Add<GroundItem>(std::move(item));
    entity.Add<vox::Networked>();
}

static Reach GetReach(vox::Scene& scene, vox::Entity player)
{
    return {scene, player, player.Get<Equipment>()};
}

// Why an item isn't there. Only out of a container in the world others can take it.
static TaskResult GetMissing(const Reach& reach, const ItemPlace& place)
{
    return place.world != 0 && FindContainer(reach, *place.GetContainer()) ? TaskResult::Gone : TaskResult::NotPossible;
}

// Takes some away from what lies there. Nothing is left of an empty pile.
static void TakeFromGround(vox::Entity ground, int count)
{
    Item& pile = ground.Get<GroundItem>().item;
    pile.count -= static_cast<std::uint16_t>(count);
    if (pile.count == 0) ground.Destroy();
}

TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const GrabTask& task)
{
    const vox::Entity ground = FindGroundItem(scene, task.item);
    if (!ground.IsValid()) return TaskResult::Gone;
    if (!IsInReach(player, ground) || task.count < 1) return TaskResult::NotPossible;
    if (task.into && task.into->world == task.item) return TaskResult::NotPossible; // a backpack into itself

    Item wanted = ground.Get<GroundItem>().item;
    wanted.count = static_cast<std::uint16_t>(std::min<int>(task.count, wanted.count)); // someone else may have taken some
    const Reach reach = GetReach(scene, player);
    const int taken = task.into ? PutInto(reach, *task.into, wanted) : GrabFrom(scene.Get<ItemTypes>(), reach.equipment, wanted); // wanted keeps what had no room
    if (taken == 0) return TaskResult::NoRoom;

    TakeFromGround(ground, taken);
    return wanted.count == 0 ? TaskResult::Done : TaskResult::Partly;
}

TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const TakeTask& task)
{
    const Reach reach = GetReach(scene, player);
    const Item* item = FindItem(reach, task.item);
    if (!item) return GetMissing(reach, task.item);
    if (task.item.world == 0 || task.count < 1) return TaskResult::NotPossible; // or he has it already

    Item wanted = *item;
    wanted.count = static_cast<std::uint16_t>(std::min<int>(task.count, item->count)); // someone else may have taken some
    const int taken = GrabFrom(scene.Get<ItemTypes>(), reach.equipment, wanted); // wanted keeps what had no room
    if (taken == 0) return TaskResult::NoRoom;

    TakeOut(reach, task.item, taken);
    return wanted.count == 0 ? TaskResult::Done : TaskResult::Partly;
}

TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const WearTask& task)
{
    const auto& types = scene.Get<ItemTypes>();
    const vox::Entity ground = FindGroundItem(scene, task.item);
    if (!ground.IsValid()) return TaskResult::Gone;
    if (!IsInReach(player, ground) || !types.Get(ground.Get<GroundItem>().item.type).wear) return TaskResult::NotPossible;

    Item item = ground.Get<GroundItem>().item;
    item.count = 1;
    std::optional<Item> old = Wear(types, player.Get<Equipment>(), std::move(item));
    if (old) CreateGroundItem(scene, std::move(*old), ground.GetWorldPosition()); // with everything that is inside

    TakeFromGround(ground, 1);
    return TaskResult::Done;
}

// Around his feet, where the most room is between the things that lie there already.
static glm::vec3 FindDropPosition(vox::Scene& scene, glm::vec3 feet)
{
    const std::vector<vox::Obstacle> obstacles = vox::GetObstacles(scene);
    glm::vec3 best = feet; // if there are walls everywhere
    float mostRoom = -1;
    for (int i = 0; i < dropDirections; ++i)
    {
        const float angle = glm::two_pi<float>() * static_cast<float>(i) / dropDirections;
        const glm::vec3 position = feet + dropDistance * glm::vec3(glm::sin(angle), 0, glm::cos(angle));
        if (!vox::IsFree(obstacles, position, dropRadius, playerHeight)) continue;

        float room = std::numeric_limits<float>::max();
        for (auto [entity, transform, ground] : scene.Each<vox::Transform, GroundItem>())
            room = std::min(room, glm::distance(transform.localPosition, position));
        if (room > mostRoom)
        {
            mostRoom = room;
            best = position;
        }
    }
    return best;
}

// Something of the same type at his feet, if one more pile fits onto it. Not valid if there is none.
static vox::Entity FindPileFor(vox::Scene& scene, const Item& item, glm::vec3 feet)
{
    const ItemType& type = scene.Get<ItemTypes>().Get(item.type);
    if (item.container || type.equippable) return {}; // these lie there one by one
    const int most = type.isBulky ? highestPile : std::numeric_limits<std::uint16_t>::max();
    for (auto [entity, transform, ground] : scene.Each<vox::Transform, GroundItem>())
        if (ground.item.type == item.type && ground.item.count + item.count <= most && glm::distance(transform.localPosition, feet) <= itemReach)
            return entity;
    return {};
}

void DropAt(vox::Scene& scene, glm::vec3 place, Item item)
{
    if (auto pile = FindPileFor(scene, item, place); pile.IsValid())
        pile.Get<GroundItem>().item.count += item.count;
    else
        CreateGroundItem(scene, std::move(item), FindDropPosition(scene, place));
}

void DropAtFeet(vox::Scene& scene, vox::Entity player, Item item)
{
    DropAt(scene, player.GetWorldPosition(), std::move(item));
}

void GiveTo(vox::Scene& scene, vox::Entity player, Item item)
{
    GrabFrom(scene.Get<ItemTypes>(), player.Get<Equipment>(), item); // item keeps what had no room
    if (item.count > 0) DropAtFeet(scene, player, std::move(item));
}

TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const WearOwnTask& task)
{
    const auto& types = scene.Get<ItemTypes>();
    const Reach reach = GetReach(scene, player);
    const Item* item = FindItem(reach, task.item);
    if (!item) return GetMissing(reach, task.item);
    if (task.item.IsWorn() || !types.Get(item->type).wear) return TaskResult::NotPossible;

    // Out first: it can be in the pockets of the trousers that it replaces.
    std::optional<Item> old = Wear(types, reach.equipment, TakeOut(reach, task.item, 1));
    if (old) DropAtFeet(scene, player, std::move(*old)); // with everything that is inside
    return TaskResult::Done;
}

TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const DropTask& task)
{
    const Reach reach = GetReach(scene, player);
    const Item* item = FindItem(reach, task.item);
    if (!item) return GetMissing(reach, task.item);
    if (task.count < 1) return TaskResult::NotPossible;

    DropAtFeet(scene, player, TakeOut(reach, task.item, std::min<int>(task.count, item->count)));
    return TaskResult::Done;
}

TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const StowTask& task)
{
    const Reach reach = GetReach(scene, player);
    const Item* item = FindItem(reach, task.item);
    if (!item) return GetMissing(reach, task.item);
    const Container* to = FindContainer(reach, task.to);
    const auto from = task.item.GetContainer();
    if (to && from && to == FindContainer(reach, *from)) return TaskResult::NotPossible;     // it is there already
    if (to && item->container && to == &*item->container) return TaskResult::NotPossible; // a backpack into itself

    Item wanted = *item;
    const int moved = PutInto(reach, task.to, wanted); // wanted keeps what had no room
    if (moved == 0) return TaskResult::NoRoom;

    TakeOut(reach, task.item, moved);
    return wanted.count == 0 ? TaskResult::Done : TaskResult::Partly;
}

TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const EquipTask& task)
{
    const Reach reach = GetReach(scene, player);
    const Item* item = FindItem(reach, task.item);
    if (!item) return GetMissing(reach, task.item);
    if (!HasFreeHands(reach.equipment) || !scene.Get<ItemTypes>().Get(item->type).equippable) return TaskResult::NotPossible;

    reach.equipment.hands = TakeOut(reach, task.item, 1);
    return TaskResult::Done;
}

// Takes away what he eats. Only if the result is Done
static TaskResult TakeFood(vox::Scene& scene, vox::Entity player, const EatTask& task)
{
    if (task.ground != 0)
    {
        const vox::Entity ground = FindGroundItem(scene, task.ground);
        if (!ground.IsValid()) return TaskResult::Gone;
        if (!IsInReach(player, ground) || ground.Get<GroundItem>().item.type != task.item.type) return TaskResult::NotPossible;
        TakeFromGround(ground, 1);
        return TaskResult::Done;
    }
    const Reach reach = GetReach(scene, player);
    if (!FindItem(reach, task.item)) return GetMissing(reach, task.item);
    TakeOut(reach, task.item, 1);
    return TaskResult::Done;
}

TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const EatTask& task)
{
    const auto& types = scene.Get<ItemTypes>();
    if (task.item.type >= types.GetAll().size() || !types.Get(task.item.type).meal) return TaskResult::NotPossible;
    const TaskResult result = TakeFood(scene, player, task);
    if (result != TaskResult::Done) return result;

    const Meal& meal = *types.Get(task.item.type).meal;
    Eat(player, meal);
    if (!meal.leaves.empty()) GiveTo(scene, player, CreateItem(types, meal.leaves));
    return TaskResult::Done;
}

void AddItemsToServer(ServerWorld& world)
{
    world.replication.Register<GroundItem>();
    world.replication.Register<HeldItem>();
    world.server.OnJoin([&world](vox::ClientId id) { AddEquipment(world.scene, id); }); // after the one in PlayerServer.cpp, which creates him

    world.scene.AddSystem("SendEquipment", [&world](vox::Scene& scene, float) { SendEquipment(scene, world.server); });

    // Until there is loot in houses.
    const auto& types = world.scene.Get<ItemTypes>();
    CreateGroundItem(world.scene, CreateItem(types, "axe"), {3, 0, -3});
    CreateGroundItem(world.scene, CreateItem(types, "stone_hammer"), {4, 0, -3});
    CreateGroundItem(world.scene, CreateItem(types, "nails", 25), {5, 0, -3});
    CreateGroundItem(world.scene, CreateItem(types, "backpack"), {1, 0, -5});
    CreateGroundItem(world.scene, CreateItem(types, "jeans"), {3, 0, -5});
    CreateGroundItem(world.scene, CreateItem(types, "log"), {-1, 0, -7});
    for (int i = 0; i < 2; ++i) CreateGroundItem(world.scene, CreateItem(types, "log", 8), {-4.0f - 2 * i, 0, -7}); // enough for the first level of carpentry, until there are trees
    CreateGroundItem(world.scene, CreateItem(types, "stick", 3), {1, 0, -7});
    CreateGroundItem(world.scene, CreateItem(types, "stone", 2), {2, 0, -7});
    CreateGroundItem(world.scene, CreateItem(types, "rope"), {3, 0, -7});
    CreateGroundItem(world.scene, CreateItem(types, "chips", 2), {5, 0, -5});
    CreateGroundItem(world.scene, CreateItem(types, "canned_beans", 3), {7, 0, -5});
    CreateGroundItem(world.scene, CreateItem(types, "can_opener"), {7, 0, -7});
    CreateGroundItem(world.scene, CreateItem(types, "water_bottle"), {5, 0, -7});
    for (int i = 0; i < 4; ++i) CreateGroundItem(world.scene, CreateItem(types, "plank"), {-3, 0, -2.0f - i});
}
