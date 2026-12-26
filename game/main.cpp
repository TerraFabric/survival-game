#include <engine/application.h>
#include <cstdio>
#include <exception>

class Game : public Application {
public:
    Game() : Application("Survival game", 1440, 810) {}

private:
    void update(const Input& input, float seconds) override {
        float dx = float(input.isDown(Key::D) - input.isDown(Key::A));
        float dy = float(input.isDown(Key::S) - input.isDown(Key::W));
        if (dx != 0 && dy != 0) dx *= 0.707f, dy *= 0.707f; // or diagonals would be faster

        const float speed = 60; // pixels per second
        x += dx * speed * seconds;
        y += dy * speed * seconds;
    }

    void render(Renderer& renderer) override {
        renderer.drawSprite(zombie, x, y);
    }

    Texture zombie{ASSETS "zombie.png"};
    float x = 232, y = 123;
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
