#include "engine/application.h"
#include <cstdio>
#include <exception>

class Game : public Application {
public:
    Game() : Application("Survival game", 1280, 720) {}

private:
    void update() override {}
    void render() override {}
};

int main() {
    try {
        Game game;
        game.run();
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
