#include <engine/application.h>
#include <cstdio>
#include <exception>

class Game : public Application {
public:
    Game() : Application("Survival game", 1280, 720) {}

private:
    void update() override {}

    void render(Renderer& renderer) override {
        // Drawn 8 times bigger than the image, so you can see its pixels.
        renderer.drawSprite(zombie, 576, 264, zombie.width * 8.0f, zombie.height * 8.0f);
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
