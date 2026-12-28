#pragma once
#include "client/building/blueprint_signs.h"
#include "client/building/build_screen.h"
#include "client/building/building_menu.h"
#include "client/building/placer.h"
#include "client/building/site_screen.h"
#include "client/crafting/craft_screen.h"
#include "client/debug/debug_window.h"
#include "client/health/death_screen.h"
#include "client/health/health_screen.h"
#include "client/inventory/inventory_screen.h"
#include "client/inventory/item_placer.h"
#include "client/inventory/world_pointer.h"
#include "client/network/connection.h"
#include "client/player/mouse_use.h"
#include "client/skills/profession_screen.h"
#include "client/skills/skills_screen.h"
#include "client/ui/hud.h"
#include "client/world/grass.h"
#include "client/world/looks.h"
#include "shared/components.h"
#include "shared/day.h"
#include "shared/grass.h"
#include "client/settings/options_screen.h"
#include "shared/world_message.h"
#include <engine/files.h>
#include <engine/renderer/texture.h>
#include <engine/scene/scene.h>

// Where you play. It reads what the server sends, updates the windows, and sends what the player asks for in them.
// Moving and looking are components of the player, and following him is one of the camera: see client/player.
class WorldScene : public Scene {
public:
    explicit WorldScene(const GameOptions& options);
    void update(const Input& input, float seconds) override;
    void render(Renderer& renderer) override;

private:
    void read(Message message);
    void readSkills(Message& message);
    void updateInterface(const Input& input, float seconds); // the windows, and clicks in the world
    void send(ItemAction action);
    void send(Task task);
    void send(BuildAction action);
    void send(const DebugAction& action);
    bool isChoosing() const; // a profession, before he can play
    SearchField* typingIn(); // the one that gets the keys now, or null
    void growGrass(); // if the floors have changed
    void openClosestDoor();
    void drawNames(Renderer& renderer) const;
    std::vector<std::string> leaveWarning() const; // what the player loses by leaving

    GameOptions options;
    Connection connection;
    WorldCopy copy{registry};         // our registry is a copy of the server's, plus what is only for the screen
    entt::entity player = entt::null; // the one we play. Null until the server has told us
    entt::entity camera = entt::null;
    MouseUse mouseUse;
    glm::ivec2 windowSize{0};
    float time = 0; // seconds since the scene started
    double days = firstMorning; // of the game. The server tells us
    float asleep = 0; // 0 is awake. At 1 it is dark, because his eyes are closed

    float frameSeconds = 1.0f / 60; // about how long a frame takes, for the frame rate

    DebugWindow debugWindow;
    OptionsScreen optionsScreen{leaveWarning()};
    Hud hud;
    InventoryScreen inventory;
    SkillsScreen skillsScreen;
    HealthScreen healthScreen;
    DeathScreen deathScreen;
    ProfessionScreen professionScreen;
    CraftScreen craftScreen;
    BuildingMenu buildingMenu;
    BuildScreen buildScreen;
    SiteScreen siteScreen;
    Placer placer;
    ItemPlacer itemPlacer;
    WorldPointer pointer;
    Looks looks;
    Texture ground{paintGround(groundImage(), mapSize)};
    entt::entity field = entt::null; // has the grass
    std::vector<glm::vec4> covered;  // where floors are, see makeGrass
    std::unique_ptr<Mesh> grass;     // made again when that changes
};
