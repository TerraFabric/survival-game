#include <engine/application.h>
#include <cstdio>
#include <exception>

class Game : public Application {
public:
    Game() : Application("Survival game", 1440, 810) {}

private:
    void update() override {}

    void render(Renderer& renderer) override {
        renderer.drawSprite(zombie, 232, 123);
    }

    Texture zombie{ASSETS "zombie.png"};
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
