#include "client/scenes/world_scene.h"
#include <cstdio>
#include <engine/application.h>
#include <exception>

// game.exe                    play alone
// game.exe --host             play, and let others join
// game.exe --join 127.0.0.1   join the game at this address
static bool readOptions(int count, char** words, GameOptions& options) {
    if (count == 1) return true;
    std::string first = words[1];
    if (first == "--host" && count == 2) options.mode = GameOptions::HostGame;
    else if (first == "--join" && count == 3) options.mode = GameOptions::JoinGame, options.address = words[2];
    else return false;
    return true;
}

int main(int count, char** words) {
    GameOptions options;
    if (!readOptions(count, words, options)) {
        std::fprintf(stderr, "Start it with nothing, with --host, or with --join and an address\n");
        return 1;
    }
    try {
        const char* titles[] = {"Survival game", "Survival game - host", "Survival game - joined"};
        const WindowPlace places[] = {WindowPlace::Fullscreen, WindowPlace::Left, WindowPlace::Right};
        Application app(titles[options.mode], 1440, 810, places[options.mode]);
        app.run(std::make_unique<WorldScene>(options));
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
