#include "items/ItemClient.h"

#include "controls/Controls.h"
#include "items/ItemTypes.h"
#include "notice/NoticeClient.h"
#include "storage/StorageClient.h"
#include "ui/ArtClient.h"

#include <vox/ui/Ui.h>

static constexpr float dragDistance = 4; // the mouse has to go this far, or it was only a click

// The paper that it is on already
static Paper GetPaper(const ItemRef& item)
{
    if (item.ground.IsValid()) return {Paper::Kind::Ground};
    if (item.place->IsInHands()) return {Paper::Kind::Hands};
    if (item.place->IsWorn()) return {Paper::Kind::Container, {*item.place->worn}}; // its own title
    return {Paper::Kind::Container, *item.place->GetContainer()};
}

bool IsOn(const ItemRef& item, const Paper& paper)
{
    return GetPaper(item) == paper;
}

static const char* FindProblem(vox::Scene& scene, const ItemRef& ref, const Item& item, const ContainerPlace& to)
{
    if (ref.ground.IsValid() && to.world != 0)
    {
        if (ref.ground.Get<vox::Networked>().id == to.world) return "Not into itself";
        if (!IsInReach(FindOwnPlayer(scene), ref.ground)) return "Too far away"; // he would have to leave the container
    }
    const OpenContainer& open = scene.Get<OpenContainer>();
    const bool known = to.world == 0 || (to.world == open.id && open.known);
    const bool hasRoom = known ? GetRoomIn(GetReach(scene), to, item) > 0 : !scene.Get<ItemTypes>().Get(item.type).isBulky; // he can try
    return hasRoom ? nullptr : "No room";
}

const char* FindProblem(vox::Scene& scene, const ItemRef& ref, const Paper& paper)
{
    const Item* item = FindItem(scene, ref);
    if (!item) return "It is gone";
    if (paper.kind == Paper::Kind::Ground) return nullptr;
    if (paper.kind == Paper::Kind::Container) return FindProblem(scene, ref, *item, paper.container);
    const ItemType& type = scene.Get<ItemTypes>().Get(item->type);
    return type.equippable || type.isBulky ? nullptr : "I don't need that in my hands";
}

// The mouse let go of it there.
static void MoveTo(vox::Scene& scene, const ItemRef& ref, const Paper& paper)
{
    const Item& item = *FindItem(scene, ref);
    if (IsOn(ref, paper)) return; // back to where it was
    if (const char* problem = FindProblem(scene, ref, paper))
    {
        ShowNotice(scene, problem);
        return;
    }

    switch (paper.kind)
    {
    case Paper::Kind::Ground: return OrderDrop(scene, *ref.place, item.count);
    case Paper::Kind::Container: return ref.place ? OrderStow(scene, *ref.place, paper.container) : OrderGrab(scene, ref.ground, item.count, paper.container);
    case Paper::Kind::Hands: return ref.place ? OrderEquip(scene, *ref.place) : OrderHold(scene, ref.ground);
    }
}

void UpdateDrag(vox::Scene& scene)
{
    auto& inventory = scene.Get<Inventory>();
    const glm::ivec2 mouse = scene.Get<vox::Ui>().GetMouse();
    const bool menuOpen = scene.Get<ItemMenu>().item.IsValid(); // then the mouse is for the menu

    if (WasPressed(scene, Action::Select) && !menuOpen)
    {
        const ItemRef item = inventory.pointedItem.IsValid() ? inventory.pointedItem : ItemRef{FindPointedItem(scene)}; // also straight from the world
        if (item.IsValid()) inventory.drag = ItemDrag{item, mouse};
    }
    if (!inventory.drag) return;

    ItemDrag& drag = *inventory.drag;
    const Item* item = FindItem(scene, drag.item);
    if (!item || menuOpen || WasPressed(scene, Action::OpenMenu)) // it isn't there anymore, or he wants something else
    {
        inventory.drag.reset();
        return;
    }
    if (glm::distance(glm::vec2(mouse), glm::vec2(drag.start)) >= dragDistance) drag.moving = true;

    if (!IsDown(scene, Action::Select)) // he let go
    {
        if (drag.moving && inventory.pointedPaper)
            MoveTo(scene, drag.item, *inventory.pointedPaper);
        else if (drag.moving && !inventory.pointed) // onto the world. On the round button nothing happens
            MoveTo(scene, drag.item, {Paper::Kind::Ground});
        inventory.drag.reset();
        return;
    }
    if (!drag.moving) return;
    inventory.pointed = true; // the world doesn't get the mouse until he lets go
    DrawPicture(scene, GetIconName(scene.Get<ItemTypes>().Get(item->type)), mouse - 8);
}
