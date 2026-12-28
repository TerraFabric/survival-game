#pragma once
#include "map_things.h"
#include "client/network/connection.h"
#include "client/player/mouse_use.h"
#include "client/world/grass_field.h"
#include "client/world/looks.h"
#include <engine/scene/scene.h>
#include <string>
#include <vector>

// The map editor, only in a Debug build: put things on the map that new worlds start with, and save it. Its window is made with ImGui.
// Nobody plays here and there is no server. What can be done with the map is in map_things.
class EditorScene : public Scene {
public:
    explicit EditorScene(const GameOptions& options); // for the menu, when it goes back there. Throws if the file of the map is broken
    void update(const Input& input, float seconds) override;
    void render(Renderer& renderer) override;

private:
    void showWindow();
    void showFile();
    void showList(); // of what can be placed
    void showSelected();
    void showContents(); // of a crate that is selected
    void askToLeave();
    void useKeys(const Input& input);
    void place(const Input& input);  // what is chosen in the list
    void select(const Input& input); // or, with nothing chosen, what is there already
    void drag(const Input& input);
    void turnSelected(float angle);
    void removeSelected();

    void remember(); // before each change, for undo
    void forget();   // when nothing changed after all
    void undo();
    void change(const std::string& map); // to all of another map
    void save();

    GameOptions options;
    entt::entity camera = entt::null;
    MouseUse mouseUse; // ImGui already keeps its part of the mouse, so this stays empty
    Looks looks;
    GrassField grass;
    glm::ivec2 windowSize{0};
    float time = 0; // seconds
    std::string news; // what went wrong, or that it was saved

    std::vector<std::string> before; // the map before each change, the newest last
    bool saved = true, wasSaved = true; // wasSaved: before the last change
    bool wantsToLeave = false;

    // What the window says
    int kind = 0; // of the list, a MapThing::Kind
    char search[64] = "";
    int count = 1; // of an item
    int storey = 0;
    bool onGrid = true, anywhere = false, randomTurn = false, hideAbove = false, lowWalls = false;
    float hour = 12;

    // Placing
    std::optional<MapThing> chosen;
    float angle = 0;
    Transform ghost; // where it would go
    std::string problem;
    bool showsGhost = false, painting = false;

    // What is selected. While the mouse button is held, it can be dragged
    entt::entity selected = entt::null;
    bool holding = false, dragging = false;
    glm::vec2 pressedAt{0}; // window pixels
    glm::vec3 grabbedAt{0}; // in the world, at the height of the thing
    Transform dragStart;
};
