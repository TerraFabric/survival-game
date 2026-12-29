#include "houses.h"
#include "shared/building.h"
#include "shared/data_file.h"
#include "shared/items.h"
#include "shared/storeys.h"

static const int tileSize = 2; // units

// The corner of a house in the world: where its plan begins, at the left and the back.
struct House {
    entt::registry& registry;
    glm::vec2 corner;

    entt::entity add(const std::string& building, glm::vec2 at, int turns, int storey) const {
        const BuildingId id = findBuilding(building);
        const Transform place = placeOnGrid(id, corner + at, turns, storey);
        return addBuilding(registry, id, place.position, place.angles.y);
    }
};

static glm::ivec2 readPoint(Entry& entry, const std::string& name) {
    const Json& list = entry.get(name, Json::List);
    if (list.values.size() != 2 || list.values[0].kind != Json::Number || list.values[1].kind != Json::Number)
        entry.fail("\"" + name + "\" needs 2 numbers", list.line);
    return {int(list.values[0].number), int(list.values[1].number)};
}

// One storey, drawn with letters. Every second line and every second letter is about the walls between the tiles:
//   +-+D+     - and | are walls, D is a wall with a door, W one with a window, and a space is nothing
//   |. .W     . is a tile of floor
//   +-+-+
// Returns how many tiles it is wide and deep.
static glm::ivec2 addStorey(const House& house, const Entry& entry, const std::vector<std::string>& lines, int storey) {
    const glm::ivec2 size = {int(lines[0].size()) / 2, int(lines.size()) / 2};
    for (int z = 0; z < int(lines.size()); ++z) {
        if (int(lines[z].size()) != 2 * size.x + 1 || lines.size() % 2 == 0) entry.fail("all lines of a storey need the same odd length, and an odd number of lines");
        for (int x = 0; x < int(lines[z].size()); ++x) {
            const char letter = lines[z][x];
            const bool alongX = z % 2 == 0, alongZ = x % 2 == 0;
            const glm::vec2 at(x, z); // a letter is one unit, because a tile is two
            if (letter == ' ' || (alongX && alongZ)) continue; // nothing, or a corner
            if (!alongX && !alongZ) {
                if (letter != '.') entry.fail(std::string("a tile is . or a space, and not ") + letter);
                house.add("floor", at, 0, storey);
                continue;
            }
            const char* const wall = letter == (alongX ? '-' : '|') ? "wall" : letter == 'D' ? "door" : letter == 'W' ? "window" : nullptr;
            if (!wall) entry.fail(std::string("a wall can't be ") + letter + " here");
            house.add(wall, at, alongX ? 0 : 1, storey);
            if (letter == 'D') house.add("wooden_door", at, alongX ? 0 : 1, storey);
            if (letter == 'W') house.add("glass_window", at, alongX ? 0 : 1, storey);
        }
    }
    return size;
}

static void addRoof(const House& house, const Entry& entry, bool pitched, glm::ivec2 size, int top) {
    if (!pitched) {
        for (int z = 0; z < size.y; ++z)
            for (int x = 0; x < size.x; ++x) house.add("flat_roof", {2 * x + 1, 2 * z + 1}, 0, top);
        return;
    }
    if (size.y != 4) entry.fail("a pitched roof is for houses that are 4 tiles deep");
    for (int x = 0; x < size.x; ++x) {
        house.add("roof", {2 * x + 1, 6}, 0, top); // the front half, and the back half turned around
        house.add("roof", {2 * x + 1, 2}, 2, top);
    }
    for (int x : {0, tileSize * size.x}) {
        house.add("gable", {x, 6}, 1, top);
        house.add("gable", {x, 2}, 3, top);
    }
}

void addHouses(entt::registry& registry) {
    readDataFile("houses.json", [&](Entry& entry) {
        const House house{registry, readPoint(entry, "at")};
        glm::ivec2 size(0);
        int storey = 0;
        for (const Json& json : entry.get("storeys", Json::List).values) {
            std::vector<std::string> lines;
            for (const Json& line : json.values) lines.push_back(line.text);
            if (lines.empty() || storey >= mostStoreys) entry.fail("a storey is a list of lines, and there can be " + std::to_string(mostStoreys) + " of them", json.line);
            size = addStorey(house, entry, lines, storey++);
        }
        addRoof(house, entry, entry.choice("roof", {"flat", "pitched"}) == 1, size, storey - 1);
        for (const Json& json : entry.get("things", Json::List).values) {
            Entry thing = entry.element(json);
            const entt::entity building = house.add(thing.text("type"), readPoint(thing, "at"), thing.level("turns"), thing.level("storey"));
            const bool full = thing.has("inside");
            thing.checkNames();
            if (!full) continue;
            Container* container = registry.try_get<Container>(building);
            if (!container) thing.fail("nothing can be inside of this");
            std::vector<entt::entity> items;
            for (const Work::Part& part : readParts(thing, "inside"))
                for (entt::entity item : addItems(registry, part.item, part.count)) items.push_back(item);
            registry.get<Container>(building).items = items;
        }
    });
}

bool isCloseToHouse(const entt::registry& registry, glm::vec3 position, float distance) {
    for (auto [entity, building, transform] : registry.view<const Building, const Transform>().each())
        if (typeOf(building.id).floor && glm::distance(transform.position, position) < distance) return true;
    return false;
}
