#include "client/scenes/menu_scene.h"
#include "client/scenes/world_scene.h"
#include "shared/items.h"
#include "shared/skills.h"
#include "shared/building.h"
#include "shared/crafting.h"
#include "shared/knowledge.h"
#include "shared/trees.h"
#include "shared/version.h"
#include <engine/application.h>
#include <engine/files.h>
#include <exception>

// game.exe                    starts with the menu
// game.exe --alone            these three skip it
// game.exe --host
// game.exe --join 127.0.0.1   the address of the host
int main(int count, char** words) {
    try {
        GameOptions options;
        WindowPlace place = WindowPlace::Fullscreen;
        std::string first = count > 1 ? words[1] : "";
        if (first == "--host" && count == 2) {
            options.mode = GameOptions::HostGame;
            place = WindowPlace::Left; // to put two games side by side
        } else if (first == "--join" && count == 3) {
            options.mode = GameOptions::JoinGame;
            options.address = words[2];
            place = WindowPlace::Right;
        } else if (count > 1 && !(first == "--alone" && count == 2)) {
            showError("Start it with nothing, with --alone, with --host, or with --join and an address.");
            return 1;
        }

        loadItems();
        loadSkills();
        loadTrees();
        loadBuildings();
        loadRecipes();
        loadKnowledge(); // last, because it uses the others
        gameVersion(); // now, because it depends on the data files that were just read

        Application app("Survival game", 1440, 810, place);
        if (first.empty()) app.run(std::make_unique<MenuScene>(options));
        else app.run(std::make_unique<WorldScene>(options));
    } catch (const std::exception& error) {
        showError(error.what());
        return 1;
    }
}
