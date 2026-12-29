#pragma once
#include "shared/ground.h"
#include "shared/squares.h"
#include <engine/renderer/image.h>
#include <future>
#include <map>
#include <string>
#include <utility>
#include <vector>

// Draws the map like one on paper: forests, roads, and buildings in the color of what they are. It shows the world as the map editor saved it, for every new world.
// So nothing on it says what has happened since, or what players have built.
// Reading the files takes long, so another thread does that, and only for the squares that someone looks at.
class MapPicture {
public:
    // How close it is: 0 is the closest, and each step shows twice as much to the side.
    static constexpr int zoomSteps = 4;
    static float unitsPerPixel(int zoom) { return 0.5f * float(1 << zoom); }

    // Call it every frame while the map is open. The corners are places in x and z. True if there is something new to see.
    bool load(glm::vec2 low, glm::vec2 high);
    // A part of the map. The corner is the top left one, in pixels of this zoom from the middle of the world. What isn't loaded yet is empty paper.
    Image cut(glm::ivec2 corner, glm::ivec2 size, int zoom) const;

private:
    using Sheet = std::vector<Image>; // one square for each zoom, or nothing if the square is empty
    using Sheets = std::vector<std::pair<Square, Sheet>>;
    // A floor on the ground.
    struct Mark {
        glm::vec2 middle, half; // x and z
        float angle;
    };
    // A thing that says what the building around it is.
    struct Sign {
        glm::vec2 place;
        std::string id;
    };
    struct Things {
        std::vector<GroundId> ground; // tiles, or nothing if it was never painted
        std::vector<glm::vec2> trees;
        std::vector<Mark> floors;
        std::vector<Sign> signs; // on all storeys
    };
    static Things read(Square square);
    static void fill(Image& image, glm::vec2 corner, const Mark& mark, glm::vec3 color);
    static void drawBuildings(Image& image, glm::vec2 corner, const std::vector<const Things*>& all);
    // These run on the other thread.
    const Things& thingsOf(Square square);
    Sheet draw(Square square);
    Sheets drawSome(const std::vector<Square>& squares); // as many of the first ones as fit in a moment

    std::map<Square, Things> things; // only for the other thread. A house can stand in two squares, so drawing one needs those around it too
    std::map<Square, Sheet> sheets;
    std::future<Sheets> drawing; // what the other thread is busy with. Closing the game waits for it, which is only a moment
};
