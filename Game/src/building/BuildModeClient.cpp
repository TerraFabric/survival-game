#include "building/BuildingClient.h"

#include "building/BuildingTypes.h"
#include "camera/PlayerCamera.h"
#include "controls/Controls.h"
#include "items/ItemClient.h"
#include "storage/Carry.h"
#include "storage/StorageTypes.h"
#include "ui/ArtClient.h"
#include "ui/WidgetsClient.h"

#include <vox/network/Client.h>
#include <vox/scene/Components.h>
#include <vox/scene/Raycast.h>
#include <vox/ui/Ui.h>

#include <cmath>
#include <vector>

static constexpr int directions = 8;
static constexpr float gridStep = 2;      // in units, from one crossing to the next
static constexpr float furnitureGridStep = 0.5f; // finer, so it can stand close to a wall on the other grid
static constexpr float snapDistance = 1;  // from an end of the preview to the end of a wall that catches it
static constexpr float gapAngle = 30;     // in degrees. To fill a gap he only has to turn the wall roughly that way
static constexpr glm::vec4 possibleColor(0.55f, 2.0f, 1.0f, 0.6f);
static constexpr glm::vec4 problemColor(1.8f, 0.5f, 0.6f, 0.6f);
static constexpr int textAboveMouse = 14; // in pixels of the ui

bool IsPlacing(vox::Scene& scene)
{
    const auto& mode = scene.Get<BuildMode>();
    return mode.type || mode.furniture.IsValid();
}

static void CreatePreview(vox::Scene& scene, BuildMode& mode)
{
    mode.preview = scene.CreateEntity();
    mode.preview.Add<vox::MeshRenderer>();
    mode.preview.Get<vox::MeshRenderer>().castsShadows = false;
    mode.preview.SetActive(false);
}

void StartPlacing(vox::Scene& scene, std::uint16_t type)
{
    auto& mode = scene.Get<BuildMode>();
    mode.type = type;
    mode.furniture = {};
    mode.ends = false;
    if (!mode.preview.IsValid()) CreatePreview(scene, mode);
}

static void StopPlacing(BuildMode& mode)
{
    if (mode.preview.IsValid()) mode.preview.Destroy();
    mode = {.turn = mode.turn}; // the next one starts with the same direction
}

// ---- Where it goes ----

static std::vector<glm::vec2> GetAllWallEnds(vox::Scene& scene)
{
    std::vector<glm::vec2> all;
    for (auto [entity, blueprint] : scene.Each<Blueprint>())
        if (blueprint.wall == 0) // a window or a door has no ends
            for (glm::vec2 end : GetWallEnds(GetBuildPlace(entity))) all.push_back(end);
    for (auto [entity, building] : scene.Each<Building>())
        for (glm::vec2 end : GetWallEnds(GetBuildPlace(entity))) all.push_back(end);
    return all;
}

// A wall from here, that way
static BuildPlace GetPlaceFrom(glm::vec2 start, glm::vec2 way, const BuildPlace& wanted)
{
    return {start + way * wanted.length * 0.5f, wanted.angle, wanted.length};
}

// From one end of a wall to the other. Its angle comes from them
static BuildPlace GetPlaceBetween(glm::vec2 from, glm::vec2 to)
{
    const glm::vec2 way = to - from;
    return {(from + to) * 0.5f, std::atan2(-way.y, way.x), glm::length(way)};
}

// Is there another end that way, no further than a wall can be long? The closest one to where it would end. size: BuildingType::size.x
static std::optional<glm::vec2> FindOtherEnd(const std::vector<glm::vec2>& ends, glm::vec2 start, glm::vec2 way, float size)
{
    constexpr float tolerance = 0.005f;
    const glm::vec2 wanted = start + way * GetLongestWall(size, way);
    std::optional<glm::vec2> best;
    for (glm::vec2 end : ends)
    {
        const float distance = glm::distance(start, end);
        if (distance < shortestWall) continue;
        const glm::vec2 toEnd = (end - start) / distance;
        if (distance > GetLongestWall(size, toEnd) + tolerance) continue;
        if (glm::dot(toEnd, way) < std::cos(glm::radians(gapAngle))) continue;
        if (!best || glm::distance(end, wanted) < glm::distance(*best, wanted)) best = end;
    }
    return best;
}

// At the end of a wall that is close to one of its own ends, or on the grid.
static BuildPlace Snap(vox::Scene& scene, const BuildPlace& wanted, float size)
{
    const std::vector<glm::vec2> ends = GetAllWallEnds(scene);
    const auto [first, second] = GetWallEnds(wanted);
    const glm::vec2 way = GetWallDirection(wanted.angle);

    float closest = snapDistance;
    std::optional<BuildPlace> snapped;
    for (glm::vec2 end : ends)
        for (const auto& [own, direction] : {std::pair(first, way), std::pair(second, -way)}) // from this end of it to the other one
        {
            const float distance = glm::distance(end, own);
            if (distance > closest) continue;
            closest = distance;
            const auto other = FindOtherEnd(ends, end, direction, size);
            snapped = other ? GetPlaceBetween(end, *other) : GetPlaceFrom(end, direction, wanted);
        }
    return snapped.value_or(GetPlaceFrom(glm::round(first / gridStep) * gridStep, way, wanted));
}

static bool IsSamePlace(const BuildPlace& a, const BuildPlace& b)
{
    const auto [a1, a2] = GetWallEnds(a);
    const auto [b1, b2] = GetWallEnds(b);
    const auto isNear = [](glm::vec2 x, glm::vec2 y) { return glm::distance(x, y) < 0.05f; };
    return (isNear(a1, b1) && isNear(a2, b2)) || (isNear(a1, b2) && isNear(a2, b1));
}

// Is a blueprint exactly there? Such as the one that he has just placed
static bool IsPlaced(vox::Scene& scene, const BuildPlace& place)
{
    for (auto [entity, blueprint] : scene.Each<Blueprint>())
        if (IsSamePlace(GetBuildPlace(entity), place)) return true;
    return false;
}

// ---- What he sees ----

static void ShowPreview(BuildMode& mode, std::shared_ptr<const vox::Mesh> mesh, const BuildPlace& place, bool possible)
{
    auto& transform = mode.preview.Get<vox::Transform>();
    transform.localPosition = {place.position.x, 0, place.position.y};
    transform.localRotation.y = place.angle;
    auto& renderer = mode.preview.Get<vox::MeshRenderer>();
    renderer.mesh = std::move(mesh);
    renderer.color = possible ? possibleColor : problemColor;
}

static float GetAngle(const BuildMode& mode) { return glm::radians(360.0f / directions * static_cast<float>(mode.turn)); }

// At the lower edge: what the keys do. The magnet is bright while it snaps
static void DrawHints(vox::Scene& scene)
{
    const glm::ivec2 room = scene.Get<vox::Ui>().GetSize();
    const glm::ivec2 position(room.x / 2 - keySignStep, room.y - keySignHeight);
    DrawKeySign(scene, position, "icon_magnet", Action::Snap, IsDown(scene, Action::Snap));
    DrawKeySign(scene, position + glm::ivec2(keySignStep, 0), "icon_turn", Action::Turn, IsDown(scene, Action::Turn));
}

// Returns where the next click places it. Nothing if it can't be there
static std::optional<BuildPlace> UpdatePreview(vox::Scene& scene, BuildMode& mode)
{
    const auto mouse = IsMouseOnPaper(scene) ? std::nullopt : GetMouseOnGround(scene);
    mode.preview.SetActive(mouse.has_value());
    if (!mouse) return {};

    const float size = scene.Get<BuildingTypes>().GetAll().at(*mode.type).size.x;
    const float angle = GetAngle(mode);
    BuildPlace place{*mouse, angle, GetLongestWall(size, GetWallDirection(angle))};
    if (IsDown(scene, Action::Snap)) place = Snap(scene, place, size);
    if (IsPlaced(scene, place)) // it is done, so it isn't a mistake that the place is taken
    {
        mode.preview.SetActive(false);
        return {};
    }
    const char* problem = FindPlaceProblem(scene, FindOwnPlayer(scene), *mode.type, place);
    ShowPreview(mode, GetBuildingMesh(scene, *mode.type, place.length), place, !problem);
    if (!problem) return place;
    WriteTextOverWorld(scene, scene.Get<vox::Ui>().GetMouse() - glm::ivec2(0, textAboveMouse), problem);
    return {};
}

// A window or a door sticks to the wall under the mouse. Returns the wall where the next click places it. Not valid if it can't be there
static vox::Entity UpdateOpeningPreview(vox::Scene& scene, BuildMode& mode)
{
    const auto mouse = IsMouseOnPaper(scene) ? std::nullopt : GetMouseOnGround(scene);
    const vox::Entity pointed = vox::Raycast(scene, scene.Get<vox::MouseRay>(), [](vox::Entity entity) { return entity.Has<Building>(); });
    const vox::Entity blueprint = pointed.IsValid() ? FindBlueprintOn(scene, pointed) : vox::Entity();
    const bool isPlaced = blueprint.IsValid() && blueprint.Get<Blueprint>().type == *mode.type; // then it is done, so it isn't a mistake
    mode.preview.SetActive(mouse && !isPlaced);
    if (!mouse || isPlaced) return {};

    const char* problem = FindOpeningProblem(scene, FindOwnPlayer(scene), *mode.type, pointed);
    const BuildPlace place = pointed.IsValid() ? GetBuildPlace(pointed) : BuildPlace{*mouse};
    ShowPreview(mode, GetBuildingMesh(scene, *mode.type, place.length), place, !problem);
    if (!problem) return pointed;
    WriteTextOverWorld(scene, scene.Get<vox::Ui>().GetMouse() - glm::ivec2(0, textAboveMouse), problem);
    return {};
}

static void UpdateOpening(vox::Scene& scene, BuildMode& mode)
{
    const vox::Entity wall = UpdateOpeningPreview(scene, mode);
    if (wall.IsValid() && WasClicked(scene)) scene.Get<vox::Client>().Send(PlaceOpeningMessage{*mode.type, wall.Get<vox::Networked>().id});
}

// What stands on its own, such as a wall
static void UpdateFreePlace(vox::Scene& scene, BuildMode& mode)
{
    if (WasPressed(scene, Action::Turn)) mode.turn = (mode.turn + 1) % directions;
    const std::optional<BuildPlace> place = UpdatePreview(scene, mode);
    DrawHints(scene);
    if (place && WasClicked(scene)) scene.Get<vox::Client>().Send(PlaceBlueprintMessage{*mode.type, *place});
}

// What he carries. A click puts it down there, and then he places nothing anymore
static void UpdateFurniturePlace(vox::Scene& scene, BuildMode& mode)
{
    if (WasPressed(scene, Action::Turn)) mode.turn = (mode.turn + 1) % directions;
    DrawHints(scene);
    const auto mouse = IsMouseOnPaper(scene) ? std::nullopt : GetMouseOnGround(scene);
    mode.preview.SetActive(mouse.has_value());
    if (!mouse) return;

    const glm::vec2 position = IsDown(scene, Action::Snap) ? glm::round(*mouse / furnitureGridStep) * furnitureGridStep : *mouse;
    const char* problem = FindPutDownProblem(scene, FindOwnPlayer(scene), mode.furniture.Get<Storage>().type, position, GetAngle(mode));
    ShowPreview(mode, mode.furniture.Get<vox::MeshRenderer>().mesh, {position, GetAngle(mode)}, !problem);
    if (problem) WriteTextOverWorld(scene, scene.Get<vox::Ui>().GetMouse() - glm::ivec2(0, textAboveMouse), problem);
    if (problem || !WasClicked(scene)) return;
    OrderPutDown(scene, position, GetAngle(mode));
    mode.ends = true;
}

// While he carries furniture: a sign with its picture and the key that starts to place it
static void OfferToPlace(vox::Scene& scene, BuildMode& mode)
{
    const vox::Entity furniture = FindCarried(scene, scene.Get<vox::Client>().GetId());
    if (!furniture.IsValid() || IsPushed(furniture)) return;
    const glm::ivec2 room = scene.Get<vox::Ui>().GetSize();
    DrawKeySign(scene, {(room.x - keySignStep) / 2, room.y - keySignHeight}, GetStorageType(scene, furniture).icon, Action::Turn, true);
    if (!WasPressed(scene, Action::Turn)) return;
    mode.furniture = furniture;
    CreatePreview(scene, mode);
}

void UpdateBuildMode(vox::Scene& scene, float)
{
    auto& mode = scene.Get<BuildMode>();
    if (mode.ends) StopPlacing(mode);
    if (mode.furniture.IsValid() && !mode.furniture.Has<CarriedBy>()) StopPlacing(mode); // it stands somewhere by now
    if (!IsPlacing(scene))
    {
        OfferToPlace(scene, mode);
        return;
    }

    if (mode.furniture.IsValid())
        UpdateFurniturePlace(scene, mode);
    else if (IsOpening(scene.Get<BuildingTypes>().GetAll().at(*mode.type)))
        UpdateOpening(scene, mode);
    else
        UpdateFreePlace(scene, mode);

    const bool rightClick = WasPressed(scene, Action::OpenMenu) && !IsMouseOnPaper(scene) && !scene.Get<ItemMenu>().IsOpen();
    mode.ends = mode.ends || rightClick || WasPressed(scene, Action::Cancel);
}
