#include "items/ItemClient.h"

#include "building/BuildingClient.h"
#include "building/DoorClient.h"
#include "controls/Controls.h"
#include "crafting/RecipeBookClient.h"
#include "needs/NeedSignsClient.h"
#include "skills/SkillPaperClient.h"
#include "items/ItemTypes.h"
#include "items/Equipment.h"
#include "player/PlayerClient.h"
#include "storage/Carry.h"
#include "storage/Storage.h"
#include "storage/StorageTypes.h"
#include "task/TaskClient.h"
#include "ui/ArtClient.h"
#include "ui/PaperWindowsClient.h"
#include "ui/SearchClient.h"

#include <vox/assets/Assets.h>
#include <vox/network/Replication.h>
#include <vox/network/Client.h>
#include <vox/scene/Components.h>
#include <vox/scene/Raycast.h>

#include <deque>
#include <memory>
#include <utility>
#include <vector>

static constexpr float nearHighlight = 1;
static constexpr float farHighlight = 0.6f; // too far away to take it

// Component of a GroundItem: if it is a pile of something bulky, one entity for each piece above the first. They are its children.
struct PileModels
{
    std::vector<vox::Entity> entities; // as many as there ever were, the others are switched off
};

static void ShowPile(vox::Scene& scene, vox::Entity ground, const Item& item)
{
    if (!ground.Has<PileModels>()) ground.Add<PileModels>();
    auto& models = ground.Get<PileModels>().entities;
    while (static_cast<int>(models.size()) < item.count - 1)
    {
        auto model = CreateModel(scene, ground);
        model.Get<vox::MeshRenderer>().mesh = scene.Get<ItemMeshes>().meshes.at(item.type);
        models.push_back(model);
        model.Get<vox::Transform>().localPosition = GetPieceOffset(static_cast<int>(models.size()));
    }
    for (int i = 0; i < static_cast<int>(models.size()); ++i) models[i].SetActive(i < item.count - 1);
}

// System: the replication brings the items, but only we know how they look.
static void PrepareGroundItems(vox::Scene& scene, float)
{
    for (auto [entity, groundItem] : scene.Each<GroundItem>())
    {
        if (!entity.Has<vox::MeshRenderer>())
            entity.Add<vox::MeshRenderer>(scene.Get<ItemMeshes>().meshes.at(groundItem.item.type));
        if (scene.Get<ItemTypes>().Get(groundItem.item.type).isBulky) ShowPile(scene, entity, groundItem.item);
    }
}

vox::Entity FindOwnPlayer(vox::Scene& scene)
{
    for (auto [entity, intent] : scene.Each<PlayerIntent>()) return entity; // only ours has one
    return {};
}

Reach GetReach(vox::Scene& scene)
{
    return {scene, FindOwnPlayer(scene), scene.Get<Equipment>()};
}

// A wall hides what is behind it, but a player doesn't, or you couldn't point at what is behind your own. A blueprint is see-through.
bool CanBePointedAt(vox::Entity entity)
{
    const vox::Entity parent = entity.GetParent();
    return !entity.Has<Player>() && !entity.Has<Blueprint>() && !entity.Has<CarriedBy>() && !(parent.IsValid() && parent.Has<Player>());
}

bool IsMouseOnPaper(vox::Scene& scene)
{
    return scene.Get<PaperWindows>().pointed || scene.Get<Inventory>().pointed || scene.Get<RecipeBook>().pointed || scene.Get<SkillPaper>().pointed || scene.Get<NeedSigns>().pointed;
}

bool WasClicked(vox::Scene& scene)
{
    return WasPressed(scene, Action::Select) && !scene.Get<ItemMenu>().IsOpen();
}

// Anything with a mesh
static vox::Entity FindPointed(vox::Scene& scene)
{
    if (IsMouseOnPaper(scene) || IsPlacing(scene)) return {};
    return vox::Raycast(scene, scene.Get<vox::MouseRay>(), CanBePointedAt);
}

vox::Entity FindPointedStorage(vox::Scene& scene)
{
    const vox::Entity pointed = FindPointed(scene);
    return pointed.IsValid() && pointed.Has<Storage>() ? pointed : vox::Entity();
}

vox::Entity FindPointedItem(vox::Scene& scene)
{
    const vox::Entity pointed = FindPointed(scene);
    if (!pointed.IsValid()) return {};
    const vox::Entity item = pointed.Has<GroundItem>() ? pointed : pointed.GetParent(); // or it is a piece of a pile
    return item.IsValid() && item.Has<GroundItem>() ? item : vox::Entity();
}

const Item* FindItem(vox::Scene& scene, const ItemRef& item)
{
    if (item.ground.IsValid()) return &item.ground.Get<GroundItem>().item;
    return item.place ? FindItem(GetReach(scene), *item.place) : nullptr;
}

// What the player thinks about now: what is in the menu, or what he drags, or what is under the mouse.
static ItemRef FindMarkedItem(vox::Scene& scene)
{
    const auto& inventory = scene.Get<Inventory>();
    if (const ItemRef& inMenu = scene.Get<ItemMenu>().item; inMenu.IsValid()) return inMenu;
    if (inventory.IsDragging()) return inventory.drag->item;
    return inventory.pointedItem.IsValid() ? inventory.pointedItem : ItemRef{FindPointedItem(scene)};
}

// System: one item gets an outline, and a weaker one if it is too far away. Also the backpack that he looks into.
static void HighlightPointedItem(vox::Scene& scene, float)
{
    const vox::Entity marked = FindMarkedItem(scene).ground;
    const vox::Entity player = FindOwnPlayer(scene);
    const vox::NetworkId open = scene.Get<Inventory>().openContainer;
    for (auto [entity, networked, groundItem, renderer] : scene.Each<vox::Networked, GroundItem, vox::MeshRenderer>())
    {
        renderer.highlight = networked.id == open ? farHighlight : 0;
        if (entity == marked) renderer.highlight = IsInReach(player, entity) ? nearHighlight : farHighlight;
        if (!entity.Has<PileModels>()) continue;
        for (vox::Entity model : entity.Get<PileModels>().entities) model.Get<vox::MeshRenderer>().highlight = renderer.highlight;
    }
}

std::deque<Task> GetTasksToFreeHands(vox::Scene& scene)
{
    const auto& equipment = scene.Get<Equipment>();
    if (!equipment.hands) return {};
    const ItemPlace inHands{.type = equipment.hands->type};
    if (const auto slot = FindStowSlot(scene.Get<ItemTypes>(), equipment)) return {StowTask{inHands, {*slot}}};
    return {DropTask{inHands, equipment.hands->count}}; // a load, or a tool that fits nowhere
}

void OrderGrab(vox::Scene& scene, vox::Entity item, int count, std::optional<ContainerPlace> into)
{
    const vox::NetworkId id = item.Get<vox::Networked>().id;
    std::deque<Task> tasks;
    if (!into && NeedsStow(scene.Get<ItemTypes>(), scene.Get<Equipment>(), item.Get<GroundItem>().item))
        tasks = GetTasksToFreeHands(scene);
    const bool staysHere = into && IsInReach(FindOwnPlayer(scene), item); // or he could walk away from the other container
    if (!staysHere) tasks.push_front(WalkToTask{id});
    tasks.push_back(GrabTask{id, count, into});
    ReplaceTasks(scene, std::move(tasks));
}

void OrderTake(vox::Scene& scene, const ItemPlace& place, int count)
{
    ReplaceTasks(scene, {TakeTask{place, count}});
}

void OrderHold(vox::Scene& scene, vox::Entity item)
{
    const vox::NetworkId id = item.Get<vox::Networked>().id;
    const Item& pile = item.Get<GroundItem>().item;
    const bool isTool = scene.Get<ItemTypes>().Get(pile.type).equippable;
    const std::optional<Item>& hands = scene.Get<Equipment>().hands;

    std::deque<Task> tasks;
    if (hands && (isTool || hands->type != pile.type)) tasks = GetTasksToFreeHands(scene); // or it is more of the same load
    tasks.push_front(WalkToTask{id});
    tasks.push_back(GrabTask{id, isTool ? 1 : pile.count});
    ReplaceTasks(scene, std::move(tasks));
}

void OrderWear(vox::Scene& scene, vox::Entity item)
{
    const vox::NetworkId id = item.Get<vox::Networked>().id;
    ReplaceTasks(scene, {WalkToTask{id}, WearTask{id}});
}

void OrderWear(vox::Scene& scene, const ItemPlace& place)
{
    ReplaceTasks(scene, {WearOwnTask{place}});
}

void OrderDrop(vox::Scene& scene, const ItemPlace& place, int count)
{
    ReplaceTasks(scene, {DropTask{place, count}});
}

void OrderStow(vox::Scene& scene, const ItemPlace& place, const ContainerPlace& to)
{
    ReplaceTasks(scene, {StowTask{place, to}});
}

void OrderEquip(vox::Scene& scene, const ItemPlace& place)
{
    std::deque<Task> tasks = GetTasksToFreeHands(scene);
    tasks.push_back(EquipTask{place});
    ReplaceTasks(scene, std::move(tasks));
}

void OrderEat(vox::Scene& scene, const ItemRef& item)
{
    if (item.place)
    {
        ReplaceTasks(scene, {EatTask{*item.place}});
        return;
    }
    const vox::NetworkId id = item.ground.Get<vox::Networked>().id;
    ReplaceTasks(scene, {WalkToTask{id}, EatTask{{.type = item.ground.Get<GroundItem>().item.type}, id}});
}

void OrderDrink(vox::Scene& scene, vox::Entity source)
{
    const vox::NetworkId id = source.Get<vox::Networked>().id;
    std::deque<Task> tasks{DrinkTask{id}};
    if (!IsInReach(FindOwnPlayer(scene), source)) tasks.push_front(WalkToTask{id});
    ReplaceTasks(scene, std::move(tasks));
}

void OrderOpen(vox::Scene& scene, vox::Entity container)
{
    const vox::NetworkId id = container.Get<vox::Networked>().id;
    std::deque<Task> tasks{OpenTask{id}};
    if (!IsInReach(FindOwnPlayer(scene), container)) tasks.push_front(WalkToTask{id});
    ReplaceTasks(scene, std::move(tasks));
}

// System: a left click on furniture. Nothing is in a well, so it shows what he can do there.
static void OpenClickedStorage(vox::Scene& scene, float)
{
    if (!WasClicked(scene)) return;
    const vox::Entity storage = FindPointedStorage(scene);
    if (!storage.IsValid()) return;
    if (GetStorageType(scene, storage).holds > 0)
        OrderOpen(scene, storage);
    else
        OpenRecipeBook(scene, storage);
}

void AddItemsToClient(vox::Scene& scene, vox::Assets& assets)
{
    auto& meshes = scene.Add<ItemMeshes>().meshes;
    for (const ItemType& type : scene.Get<ItemTypes>().GetAll())
    {
        meshes.push_back(assets.GetMesh(type.mesh));
        CheckPicture(scene, GetIconName(type)); // now, and not when someone picks it up
    }

    scene.Add<ItemMenu>();
    scene.Add<BuildingPress>();
    scene.Add<Inventory>();
    scene.Add<Equipment>();
    scene.Get<vox::Client>().On<EquipmentMessage>([&scene](const EquipmentMessage& message) {
        scene.Get<Equipment>() = message.equipment;
    });
    scene.Get<vox::ClientReplication>().Register<GroundItem>();
    scene.Get<vox::ClientReplication>().Register<HeldItem>();

    // They run in this order.
    scene.AddSystem("PrepareGroundItems", PrepareGroundItems);
    scene.AddSystem("ShowHeldItems", ShowHeldItems);
    scene.AddSystem("UpdateInventory", UpdateInventory);
    scene.AddSystem("UpdatePaperWindows", UpdatePaperWindows); // after all that show papers
    scene.AddSystem("UpdateSearches", UpdateSearches);     // after the papers, which have the searches
    scene.AddSystem("UpdateDrag", UpdateDrag);         // after the papers: the picture at the mouse is in front
    scene.AddSystem("OpenClickedStorage", OpenClickedStorage); // before the menu, which closes with a click
    scene.AddSystem("ClickBlueprint", ClickBlueprint);     // the same
    scene.AddSystem("UseDoors", UseDoors);           // the same
    scene.AddSystem("UpdatePushing", UpdatePushing); // after the doors, which have the same key
    scene.AddSystem("UpdateBuildMode", UpdateBuildMode);    // the same
    scene.AddSystem("UpdateItemMenu", UpdateItemMenu); // after the inventory, to be in front of it
    scene.AddSystem("HighlightPointedItem", HighlightPointedItem);
}
