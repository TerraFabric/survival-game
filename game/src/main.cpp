#include "client/map/map_buildings.h"
#include "client/network/player_id.h"
#include "client/scenes/menu_scene.h"
#include "client/scenes/world_scene.h"
#include "client/settings/settings.h"
#include "client/ui/art.h"
#include "server/world_files.h"
#include "shared/ground.h"
#include "shared/health.h"
#include "shared/items.h"
#include "shared/needs.h"
#include "shared/plants.h"
#include "shared/appearance.h"
#include "shared/professions.h"
#include "shared/skills.h"
#include "shared/building.h"
#include "shared/crafting.h"
#include "shared/knowledge.h"
#include "shared/trees.h"
#include "shared/version.h"
#include "shared/zombies.h"
#include <engine/application.h>
#include <engine/files.h>
#include <exception>
#include <string>
#include <vector>

// game.exe                    starts with the menu
// game.exe --alone            these three skip it. The first two go on in the world that was played last
// game.exe --host
// game.exe --join 127.0.0.1   the address of the host
// With --player 2 at the end you are someone else, to play with two windows on one computer.
int main(int count, char** words) {
    try {
        GameOptions options;
        loadSettings();
        WindowPlace place = settings().graphics.fullscreen ? WindowPlace::Fullscreen : WindowPlace::Middle;
        std::vector<std::string> rest(words + 1, words + count);
        int player = 1;
        if (rest.size() >= 2 && rest[rest.size() - 2] == "--player") {
            const std::string& number = rest.back();
            if (number.size() != 1 || number[0] < '1' || number[0] > '9') {
                showError("After --player comes a number from 1 to 9.");
                return 1;
            }
            player = number[0] - '0';
            rest.resize(rest.size() - 2);
        }
        std::string first = rest.empty() ? "" : rest[0];
        if (first == "--host" && rest.size() == 1) {
            options.mode = GameOptions::HostGame;
            place = WindowPlace::Left; // to put two games side by side
        } else if (first == "--join" && rest.size() == 2) {
            options.mode = GameOptions::JoinGame;
            options.address = rest[1];
            place = WindowPlace::Right;
        } else if (!rest.empty() && !(first == "--alone" && rest.size() == 1)) {
            showError("Start it with nothing, with --alone, with --host, or with --join and an address. After that, --player 2 is possible.");
            return 1;
        }
        options.id = playerId(player);
        options.worlds = worldsFolder(player); // each has his own, so two windows don't save over each other
        const std::vector<std::string> worlds = worldsIn(options.worlds);
        options.world = worlds.empty() ? newWorldName(options.worlds) : worlds[0]; // for who skips the menu

        loadSkills();
        loadNeeds();
        loadHealth();
        loadItems();
        loadZombies();
        loadAppearance();
        loadProfessions();
        loadTrees();
        loadPlants();
        loadGrounds();
        loadBuildings();
        loadMapBuildings();
        loadRecipes();
        loadKnowledge(); // last, because it uses the others
        gameVersion(); // now, because it depends on the data files that were just read

        Application app("Survival game", 1440, 810, place, settings().graphics);
        loadArt(app.ui()); // after the window, because it goes to the graphics card
        if (first.empty()) app.run(std::make_unique<MenuScene>(options));
        else app.run(std::make_unique<WorldScene>(options));
    } catch (const std::exception& error) {
        showError(error.what());
        return 1;
    }
}
