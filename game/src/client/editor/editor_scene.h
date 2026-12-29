#pragma once
#include "forest.h"
#include "map_things.h"
#include "roads.h"
#include "saved_buildings.h"
#include "client/network/connection.h"
#include "client/player/mouse_use.h"
#include "client/world/grass_field.h"
#include "client/world/looks.h"
#include "server/world_squares.h"
#include "shared/ground.h"
#include <engine/scene/scene.h>
#include <functional>
#include <string>
#include <vector>

// The map editor, only in a Debug build: put things on the map that new worlds start with, and save it. Its window is made with ImGui.
// Nobody plays here and there is no server. Only the squares around the camera are loaded. What can be done with the map is in map_things.
class EditorScene : public Scene {
public:
    explicit EditorScene(const GameOptions& options); // for the menu, when it goes back there. Throws if the file of the map is broken
    void update(const Input& input, float seconds) override;
    void render(Renderer& renderer) override;

private:
    void showWindow();
    void showFile();
    void showList(); // of what can be placed
    void showGrounds(); // what he can paint with
    void showRoad();
    void showSavedBuildings();
    void showForest();
    void showSelected();
    void showContents(); // of a crate that is selected
    void askToLeave();
    void useKeys(const Input& input);
    void place(const Input& input);  // what is chosen in the list
    void paintGround(const Input& input);
    void growForest(const Input& input);
    // While the mouse button is held: use is called for all places on the way of the mouse.
    void brush(const Input& input, float size, bool round, const std::function<void(glm::vec3)>& use);
    void drawBrush(float size, bool round);
    void markArea(const Input& input); // drag from one corner to the other
    void saveArea();
    void placeCopy(const Input& input);
    void drawCopy(Renderer& renderer);
    void planRoad(const Input& input); // click its points, and then a right click builds it
    void buildRoad();
    void select(const Input& input); // or, with nothing chosen, what is there already
    void drag(const Input& input);
    void turnSelected(float angle);
    void moveSelected(const Transform& place); // with the window in it, if it is a wall
    void removeSelected();

    void updateSquares();
    // Before each change, for undo: what is around it. The usual distance is more than the largest building.
    void remember(glm::vec3 place, float around = 8);
    void rememberMore(glm::vec3 place, float around = 8); // when the same change also reaches another place
    void remember(const std::set<Square>& squares);
    void forget(); // when nothing changed after all
    void undo();
    void startFrom(const SquareTexts& map); // instead of the whole map that is there
    void save();

    GameOptions options;
    WorldSquares squares;
    entt::entity camera = entt::null;
    glm::ivec2 goTo{0}; // the place he typed
    glm::vec3 lastPlace{0}; // of the camera, where everything could be loaded
    MouseUse mouseUse; // ImGui already keeps its part of the mouse, so this stays empty
    Looks looks;
    GrassField grass;
    glm::ivec2 windowSize{0};
    float time = 0; // seconds
    std::string news; // what went wrong, or that it was saved

    std::vector<SquareTexts> before; // the squares that each change touched, as they were. The newest is the last
    std::set<Square> touched;        // since it was saved
    bool saved = true, wasSaved = true; // wasSaved: before the last change
    bool wantsToLeave = false;

    // What the window says
    int kind = 0; // of the list, a MapThing::Kind, or one of those after them, such as for the ground
    char search[64] = "";
    int count = 1; // of an item
    int storey = 0;
    bool onGrid = true, anywhere = false, randomTurn = false, hideAbove = false, lowWalls = false;
    bool hidBefore = false; // one of these two, in the last frame
    float hour = 12;

    // Placing
    std::optional<MapThing> chosen;
    float angle = 0;
    Transform ghost; // where it would go
    std::string problem;
    bool showsGhost = false, painting = false;

    // Painting the ground, or a forest. It uses painting too
    std::optional<GroundId> ground; // with this
    float brushSize = 4;            // units from side to side
    bool roundBrush = true;
    glm::vec3 brushPlace{0};

    // A road
    Road road;
    bool curved = true, clearsWay = true;
    std::vector<glm::vec2> roadPoints; // x and z

    std::vector<ForestType> forests; // he can change their amounts until he leaves
    int forest = 0;
    float forestSize = 20; // units, of the brush
    bool clearsForest = false;

    // An area that becomes a saved building
    glm::vec2 areaFrom{0}, areaTo{0}; // two corners, x and z
    bool marking = false; // while he drags
    char areaName[40] = "";
    std::vector<std::string> buildingNames; // of all that are saved

    // The saved building that he places
    std::string copied; // its name, or empty
    entt::registry copiedThings;
    CopyPlace copyPlace;
    bool showsCopy = false;

    // What is selected. While the mouse button is held, it can be dragged
    entt::entity selected = entt::null;
    bool holding = false, dragging = false;
    glm::vec2 pressedAt{0}; // window pixels
    glm::vec3 grabbedAt{0}; // in the world, at the height of the thing
    Transform dragStart;
};
