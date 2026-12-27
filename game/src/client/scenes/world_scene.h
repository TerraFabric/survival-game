#pragma once
#include "client/building/blueprint_signs.h"
#include "client/building/build_screen.h"
#include "client/building/building_menu.h"
#include "client/building/placer.h"
#include "client/building/site_screen.h"
#include "client/crafting/craft_screen.h"
#include "client/inventory/inventory_screen.h"
#include "client/inventory/item_placer.h"
#include "client/inventory/world_pointer.h"
#include "client/network/connection.h"
#include "client/player/auto_walk.h"
#include "client/player/camera.h"
#include "client/player/own_player.h"
#include "client/skills/skills_screen.h"
#include "client/ui/hud.h"
#include "client/world/grass.h"
#include "client/world/looks.h"
#include "shared/components.h"
#include "shared/grass.h"
#include "client/settings/options_screen.h"
#include "shared/world_message.h"
#include <engine/files.h>
#include <engine/renderer/texture.h>
#include <engine/scene/scene.h>

// Where you play: shows the world, and turns the keyboard and mouse into messages to the server.
class WorldScene : public Scene {
public:
    explicit WorldScene(const GameOptions& options);
    void update(const Input& input, float seconds) override;
    void render(Renderer& renderer) override;

private:
    void read(Message message);
    void readSkills(Message& message);
    void play(const Input& input, float seconds);
    void send(ItemAction action);
    void send(Task task);
    void send(BuildAction action);
    SearchField* typingIn(); // the one that gets the keys now, or null
    void drawNames(Renderer& renderer) const;
    std::vector<std::string> leaveWarning() const; // what the player loses by leaving

    GameOptions options;
    Connection connection;
    WorldCopy copy{registry};         // our registry is a copy of the server's, plus what is only for the screen
    entt::entity player = entt::null; // the one we play. Null until the server has told us
    OwnPlayer ownPlayer;
    AutoWalk autoWalk;
    CameraTurn cameraTurn;
    bool rightClickTaken = false; // in the last frame, by a window or by something under the mouse
    bool looking = false;
    glm::ivec2 windowSize{0};
    float time = 0; // seconds since the scene started

    float frameSeconds = 1.0f / 60; // about how long a frame takes, for the frame rate

    OptionsScreen optionsScreen{leaveWarning()};
    Hud hud;
    InventoryScreen inventory;
    SkillsScreen skillsScreen;
    CraftScreen craftScreen;
    BuildingMenu buildingMenu;
    BuildScreen buildScreen;
    SiteScreen siteScreen;
    Placer placer;
    ItemPlacer itemPlacer;
    WorldPointer pointer;
    Looks looks;
    Texture ground{paintGround(groundImage(), mapSize)};
    Mesh grass{makeGrass(groundImage(), mapSize)};
};
