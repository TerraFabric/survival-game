#pragma once
#include "shared/ground.h"
#include "shared/squares.h"
#include <engine/renderer/diorama.h>
#include <future>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

// Draws the map seen from above at an angle: forests, roads, and buildings that stand on it, in the color of what they are.
// It shows the world as the map editor saved it, for every new world. So nothing on it says what has happened since, or what players have built.
// Reading the files takes long, so another thread does that, and only for the squares that someone looks at.
class MapPicture {
public:
    MapPicture();
    // Every frame while the map is open. What isn't loaded yet is an empty field.
    const Texture& draw(const DioramaView& view);

private:
    // A square as the other thread makes it, before it goes to the graphics card.
    struct Drawn {
        Square square;
        Image ground{0, 0}; // 0 pixels if the square is empty
        std::vector<Vertex> houses;
    };
    struct Sheet {
        std::unique_ptr<Texture> ground; // or null if the square is empty
        std::unique_ptr<Mesh> houses;    // or null
    };
    // A thing that says what the building around it is.
    struct Sign {
        glm::vec2 place;
        std::string id;
        float top; // how high the building is at least
    };
    struct Things {
        std::vector<GroundId> ground;  // tiles, or nothing if it was never painted
        std::vector<glm::vec2> trees;
        std::vector<glm::vec2> floors; // only the ones on the ground, each 2 x 2 units
        std::vector<Sign> signs;       // on all storeys
    };
    // These run on the other thread.
    static Things read(Square square);
    const Things& thingsOf(Square square);
    Drawn make(Square square);
    static std::vector<Vertex> makeHouses(Square square, const std::vector<const Things*>& all);
    std::vector<Drawn> makeSome(const std::vector<Square>& squares); // as many of the first ones as fit in a moment

    void load(const DioramaView& view, const std::set<Square>& wanted);

    std::map<Square, Things> things; // only for the other thread. A house can stand in two squares, so drawing one needs those around it too
    std::map<Square, Sheet> sheets;
    Mesh flat; // the ground of one square
    Diorama diorama;
    std::future<std::vector<Drawn>> drawing; // what the other thread is busy with. Closing the game waits for it, which is only a moment
};
