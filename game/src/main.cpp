#include "client/scenes/world_scene.h"
#include <engine/application.h>
#include <cstdio>
#include <exception>

int main() {
    try {
        Application app("Survival game", 1440, 810);
        app.run(std::make_unique<WorldScene>());
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
