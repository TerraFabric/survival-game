#pragma once

#include "items/Item.h"
#include "items/ItemPlaces.h"
#include "task/Task.h"

#include <vox/rendering/Mesh.h>

#include <glm/glm.hpp>
#include <compare>
#include <deque>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

struct ItemType;

// What the Client.cpp files of the items share

// An item that the mouse can take: one of these two, or none
struct ItemRef
{
    vox::Entity ground;             // it lies in the world
    std::optional<ItemPlace> place; // our player has it, or it is in a container that he looks into

    bool IsValid() const { return ground.IsValid() || place; }
    bool operator==(const ItemRef&) const = default;
};

// Data of the scene: the menu after a right click. It is about one of these four, and without any it is closed
struct ItemMenu
{
    ItemRef item;
    vox::Entity storage;
    vox::Entity blueprint;
    vox::Entity building;
    glm::ivec2 position{0}; // its top left corner, in pixels of the ui
    int openOption = -1;    // this one shows how many next to it, such as "Grab 1". -1 for none
    float seconds = 0;        // since it is open
    int pointedOption = -1;   // the row with the mouse, and for how long. -1: none
    float pointedSeconds = 0;

    bool IsOpen() const { return item.IsValid() || storage.IsValid() || blueprint.IsValid() || building.IsValid(); }
};

// Data of the scene: the right mouse button went down on a building. Walls are everywhere in a house, and the same button looks around.
// So their menu opens only after a short click, when he lets go.
struct BuildingPress
{
    vox::Entity building;
    float seconds = 0; // since then
};

// What a paper of the inventory is about
struct Paper
{
    enum class Kind
    {
        Hands,
        Container,
        Ground // what lies around him
    };

    Kind kind = Kind::Hands;
    ContainerPlace container; // only for Container
    auto operator<=>(const Paper&) const = default; // to compare them, and to find them in a map
};

// Something that the mouse takes from one paper to another
struct ItemDrag
{
    ItemRef item;
    glm::ivec2 start{0}; // where the mouse went down
    bool moving = false; // or it may still be only a click
};

// Data of the scene: the papers that show what our player has
struct Inventory
{
    bool open = false;
    bool pointed = false; // the mouse is on its button or drags something, so it isn't on the world
    ItemRef pointedItem;
    std::optional<Paper> pointedPaper;
    vox::NetworkId openContainer = 0; // what the sheet on the left shows. 0: the ground
    vox::Entity pointedTab; // the furniture or the backpack on the ground that this tab is for
    std::optional<ItemDrag> drag;
    std::map<Paper, float> scrolled; // how many rows are above the first one that is shown. A touchpad also makes parts of a row

    bool IsDragging() const { return drag && drag->moving; }
};

// Data of the scene: how each type looks
struct ItemMeshes
{
    std::vector<std::shared_ptr<const vox::Mesh>> meshes; // in the order of ItemTypes
};

// ItemClient.cpp
vox::Entity FindOwnPlayer(vox::Scene& scene);      // not valid before the server has sent him
Reach GetReach(vox::Scene& scene);                 // of our player
vox::Entity FindPointedItem(vox::Scene& scene);    // in the world
vox::Entity FindPointedStorage(vox::Scene& scene); // the same for furniture
bool CanBePointedAt(vox::Entity entity);            // can it be in front of something else for the mouse? Players and blueprints can't
bool IsMouseOnPaper(vox::Scene& scene);            // on a paper or a round button, so it isn't on the world
bool WasClicked(vox::Scene& scene);                // with the left button. Not if the menu is open, then the click is for it
const Item* FindItem(vox::Scene& scene, const ItemRef& item); // nullptr if it isn't there anymore

std::deque<Task> GetTasksToFreeHands(vox::Scene& scene); // before he can take something else into them. Nothing if they are free

// Our player walks there and takes this many of the pile. Without "into" it goes wherever he has room
void OrderGrab(vox::Scene& scene, vox::Entity item, int count, std::optional<ContainerPlace> into = {});
void OrderTake(vox::Scene& scene, const ItemPlace& place, int count); // the same out of a container in the world
void OrderHold(vox::Scene& scene, vox::Entity item); // he walks there and takes it into his hands, which get free first
void OrderWear(vox::Scene& scene, vox::Entity item); // he walks there and puts it on
void OrderWear(vox::Scene& scene, const ItemPlace& place); // something in a container or in his hands
void OrderDrop(vox::Scene& scene, const ItemPlace& place, int count); // also to take off what he wears
void OrderStow(vox::Scene& scene, const ItemPlace& place, const ContainerPlace& to);
void OrderEquip(vox::Scene& scene, const ItemPlace& place); // his hands get free first
void OrderEat(vox::Scene& scene, const ItemRef& item); // or drink. What lies on the ground stays there, he walks to it
void OrderDrink(vox::Scene& scene, vox::Entity source); // he walks there, to a well for example
void OrderOpen(vox::Scene& scene, vox::Entity container); // furniture, or a backpack on the ground: he walks there and looks into it

// HeldItemClient.cpp
glm::vec3 GetPieceOffset(int index);                            // from the first piece of a pile to this one, on top of it
vox::Entity CreateModel(vox::Scene& scene, vox::Entity parent); // still without a mesh
void ShowHeldItems(vox::Scene& scene, float seconds); // system: puts the model into the hands of each player

// InventoryDragClient.cpp
bool IsOn(const ItemRef& item, const Paper& paper);                                  // is it there already?
const char* FindProblem(vox::Scene& scene, const ItemRef& item, const Paper& paper); // why it can't go there, for the player. nullptr if it can
void UpdateDrag(vox::Scene& scene, float seconds);                                   // system: takes items from one paper to another

// ContainerTabsClient.cpp: one sheet is for the ground and for all containers around him. Tabs at its right edge choose what is on it
Paper GetSharedPaper(vox::Scene& scene);                            // what is on it now
int GetTabsHeight(vox::Scene& scene);                               // the sheet has to be this high, or tabs would hang in the air
void UpdateContainerTabs(vox::Scene& scene, glm::ivec2 corner);     // draws them, before the sheet that covers a bit of them. corner: its right upper one

// InventoryClient.cpp
std::string GetIconName(const ItemType& type);          // of its picture in notebook.json
void UpdateInventory(vox::Scene& scene, float seconds); // system: opens and closes the Inventory, and shows its papers
void ShowContainer(vox::Scene& scene, vox::NetworkId id); // opens the Inventory with this one on the sheet on the left

// ItemMenuClient.cpp
void UpdateItemMenu(vox::Scene& scene, float seconds); // system: opens, draws and closes the ItemMenu
