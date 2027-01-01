#include "building/BuildingClient.h"

#include "building/BuildingTypes.h"
#include "items/ItemClient.h"

#include <vox/scene/Components.h>
#include <vox/scene/Environment.h>

#include <algorithm>
#include <cmath>

// Is our player in a room? Walls stand anywhere, so nothing in the world says where a room is. We find out as water would:
// it runs from him over a fine grid, and walls stop it. If it can't run far, he is in a room, and the walls it touched are around it.
// A wall with a door stops it too, open or not.
// While he is inside, the walls in front of the room are low, and what is outside of it gets dark.

static constexpr float cellSize = 0.25f;  // in units
static constexpr int reach = 120;         // in cells, to each side of him. If the water gets so far, he is outside
static constexpr int gridWidth = 2 * reach + 1;
static constexpr float darkness = 0.45f;  // how bright it still is outside of his room
static constexpr float fadeSeconds = 0.25f; // from bright to dark and back
static constexpr float closedGap = 0.15f; // in units. Ends of walls that nearly touch let nothing through
static constexpr float leastFacing = 0.35f; // how much a wall has to face the camera. Seen from its side, it hides little

struct WallLine
{
    vox::Entity entity;
    glm::vec2 from{0}, to{0}; // x and z, from the middle of the grid
    glm::vec2 way{0};         // from one end to the other, 1 long
    glm::vec2 facing{0};      // to one of its two sides, 1 long
    bool isInTheWay = false;
};

struct Cell
{
    int wallToRight = -1; // the WallLine between this cell and the next one in x, -1 if there is none
    int wallBelow = -1;   // and in z
    bool isWet = false;
};

// Data of the scene: how bright each cell is now, on its way to what it should be. 1 is as bright as without it
struct RoomLight
{
    glm::ivec2 middle{0};     // the cell in the middle of the grid, counted from the middle of the world
    std::vector<float> cells = std::vector<float>(gridWidth * gridWidth, 1.0f);
    float beyond = 1;
};

static float Cross(glm::vec2 a, glm::vec2 b) { return a.x * b.y - a.y * b.x; }

static bool DoLinesCross(glm::vec2 a1, glm::vec2 a2, glm::vec2 b1, glm::vec2 b2)
{
    const glm::vec2 a = a2 - a1, b = b2 - b1;
    return Cross(a, b1 - a1) * Cross(a, b2 - a1) <= 0 && Cross(b, a1 - b1) * Cross(b, a2 - b1) <= 0; // the ends of each are on both sides of the other
}

static std::vector<WallLine> GetWallLines(vox::Scene& scene, glm::vec2 middle)
{
    const auto& types = scene.Get<BuildingTypes>();
    std::vector<WallLine> walls;
    for (auto [entity, building] : scene.Each<Building>())
    {
        if (types.GetAll().at(building.type).shape != BuildingShape::Wall) continue;
        BuildPlace place = GetBuildPlace(entity);
        if (glm::distance(place.position, middle) > reach * cellSize * 1.5f) continue; // not even in a corner of the grid
        place.position -= middle;
        const auto [from, to] = GetWallEnds(place);
        const glm::vec2 way = GetWallDirection(place.angle);
        walls.push_back({entity, from, to, way, {-way.y, way.x}});
    }
    return walls;
}

static int GetIndex(int x, int z) { return (z + reach) * gridWidth + x + reach; }

// Notes in the cells around a wall where it stands between two of them. longer: in units, at both ends
static void AddToGrid(std::vector<Cell>& grid, const WallLine& wall, int number, float longer)
{
    const glm::vec2 from = wall.from - wall.way * longer, to = wall.to + wall.way * longer;
    const glm::vec2 low = glm::min(from, to) / cellSize, high = glm::max(from, to) / cellSize;
    const auto clamp = [](float place) { return std::clamp(static_cast<int>(std::floor(place)), -reach, reach); };
    for (int z = clamp(low.y); z <= clamp(high.y); ++z)
        for (int x = clamp(low.x); x <= clamp(high.x); ++x)
        {
            const glm::vec2 here = glm::vec2(x, z) * cellSize;
            Cell& cell = grid[GetIndex(x, z)];
            if (DoLinesCross(here, here + glm::vec2(cellSize, 0), from, to)) cell.wallToRight = number;
            if (DoLinesCross(here, here + glm::vec2(0, cellSize), from, to)) cell.wallBelow = number;
        }
}

// The cells next to him, without those behind a wall. from: where he is, from the middle of the grid
static std::vector<glm::ivec2> GetFirstCells(const std::vector<WallLine>& walls, glm::vec2 from)
{
    std::vector<glm::ivec2> first;
    for (int z = -1; z <= 1; ++z)
        for (int x = -1; x <= 1; ++x)
        {
            const glm::vec2 cell = glm::vec2(x, z) * cellSize;
            if (std::none_of(walls.begin(), walls.end(), [&](const WallLine& wall) { return DoLinesCross(from, cell, wall.from, wall.to); })) first.push_back({x, z});
        }
    return first;
}

// Lets the water run from these cells, and marks the walls that it touches from the side away from the camera. Returns false if it ran out.
static bool FillRoom(std::vector<Cell>& grid, std::vector<WallLine>& walls, std::vector<glm::ivec2> open, glm::vec2 toCamera)
{
    if (open.empty()) return false; // he is in the middle of a wall
    for (glm::ivec2 cell : open) grid[GetIndex(cell.x, cell.y)].isWet = true;
    while (!open.empty())
    {
        const glm::ivec2 here = open.back();
        open.pop_back();
        if (std::max(std::abs(here.x), std::abs(here.y)) == reach) return false;

        for (glm::ivec2 step : {glm::ivec2(1, 0), {-1, 0}, {0, 1}, {0, -1}})
        {
            const glm::ivec2 there = here + step;
            const glm::ivec2 first = glm::min(here, there); // it knows what is between the two
            const Cell& cell = grid[GetIndex(first.x, first.y)];
            const int number = step.x != 0 ? cell.wallToRight : cell.wallBelow;
            if (number >= 0)
            {
                WallLine& wall = walls[number];
                const glm::vec2 outwards = glm::dot(wall.facing, glm::vec2(step)) > 0 ? wall.facing : -wall.facing;
                if (glm::dot(outwards, toCamera) > leastFacing) wall.isInTheWay = true;
                continue;
            }
            Cell& next = grid[GetIndex(there.x, there.y)];
            if (!next.isWet) open.push_back(there);
            next.isWet = true;
        }
    }
    return true;
}

// Along the ground, 1 long. 0 if it looks straight down, then no wall is in the way
static glm::vec2 GetWayToCamera(vox::Scene& scene)
{
    const vox::Entity camera = scene.Get<vox::Environment>().mainCamera;
    if (!camera.IsValid()) return {0, 0};
    const glm::vec3 back = camera.GetWorldMatrix()[2]; // a camera looks along its -z
    const glm::vec2 way(back.x, back.z);
    return glm::length(way) < 0.01f ? glm::vec2(0) : glm::normalize(way);
}

// Fills the room from the cell that he is in. The cells always lie at the same places in the world, or the edge of the dark would tremble while he walks.
static Room FindRoom(vox::Scene& scene, std::vector<Cell>& grid, glm::ivec2 middleCell, glm::vec2 position)
{
    const glm::vec2 middle = (glm::vec2(middleCell) + 0.5f) * cellSize;
    std::vector<WallLine> walls = GetWallLines(scene, middle);
    if (walls.empty()) return {};
    for (float longer : {closedGap, 0.0f}) // the walls themselves last, or the longer end of the next one would count instead of them
        for (int i = 0; i < static_cast<int>(walls.size()); ++i) AddToGrid(grid, walls[i], i, longer);

    if (!FillRoom(grid, walls, GetFirstCells(walls, position - middle), GetWayToCamera(scene))) return {};
    Room room{true};
    for (const WallLine& wall : walls)
        if (wall.isInTheWay) room.wallsInTheWay.push_back(wall.entity);
    return room;
}

// He is in another cell, so the grid moves with him. What is in both keeps its brightness.
static void MoveLight(RoomLight& light, glm::ivec2 middle)
{
    const glm::ivec2 moved = middle - light.middle;
    if (moved == glm::ivec2(0)) return;
    std::vector<float> cells(light.cells.size(), light.beyond);
    for (int z = -reach; z <= reach; ++z)
        for (int x = -reach; x <= reach; ++x)
        {
            const glm::ivec2 old = glm::ivec2(x, z) + moved;
            if (std::max(std::abs(old.x), std::abs(old.y)) <= reach) cells[GetIndex(x, z)] = light.cells[GetIndex(old.x, old.y)];
        }
    light.cells = std::move(cells);
    light.middle = middle;
}

static float FadeTo(float now, float wanted, float step) { return now < wanted ? std::min(now + step, wanted) : std::max(now - step, wanted); }

// Also one cell further than the water, for the walls around the room: they have a thickness
static bool IsInRoom(const std::vector<Cell>& grid, int x, int z)
{
    for (int j = std::max(z - 1, -reach); j <= std::min(z + 1, reach); ++j)
        for (int i = std::max(x - 1, -reach); i <= std::min(x + 1, reach); ++i)
            if (grid[GetIndex(i, j)].isWet) return true;
    return false;
}

static void FadeLight(RoomLight& light, const std::vector<Cell>& grid, bool isInside, float seconds)
{
    const float step = (1 - darkness) * seconds / fadeSeconds;
    light.beyond = FadeTo(light.beyond, isInside ? darkness : 1, step);
    for (int z = -reach; z <= reach; ++z)
        for (int x = -reach; x <= reach; ++x)
        {
            float& cell = light.cells[GetIndex(x, z)];
            cell = FadeTo(cell, !isInside || IsInRoom(grid, x, z) ? 1 : darkness, step);
        }
}

static void ShowLight(vox::Scene& scene, const RoomLight& light)
{
    auto& brightness = scene.Get<vox::Environment>().brightness;
    brightness.size = {gridWidth, gridWidth};
    brightness.cellSize = cellSize;
    brightness.corner = glm::vec2(light.middle - reach) * cellSize;
    brightness.beyond = light.beyond;
    brightness.cells.resize(light.cells.size());
    std::transform(light.cells.begin(), light.cells.end(), brightness.cells.begin(), [](float cell) { return static_cast<unsigned char>(std::round(cell * 255)); });
}

// System
static void UpdateRoom(vox::Scene& scene, float seconds)
{
    const vox::Entity player = FindOwnPlayer(scene);
    if (!player.IsValid()) return;
    const glm::vec3 position = player.GetWorldPosition();
    const glm::ivec2 middle = glm::floor(glm::vec2(position.x, position.z) / cellSize);

    std::vector<Cell> grid(gridWidth * gridWidth);
    auto& room = scene.Get<Room>();
    room = FindRoom(scene, grid, middle, {position.x, position.z});

    auto& light = scene.Get<RoomLight>();
    if (!room.isInside && light.beyond == 1) // and nothing fades any more: all cells take as long as this
    {
        scene.Get<vox::Environment>().brightness.size = {0, 0};
        light = {.middle = middle};
        return;
    }
    MoveLight(light, middle);
    FadeLight(light, grid, room.isInside, seconds);
    ShowLight(scene, light);
}

void AddRoom(vox::Scene& scene)
{
    scene.Add<Room>();
    scene.Add<RoomLight>();
    scene.AddSystem("UpdateRoom", UpdateRoom);
}
