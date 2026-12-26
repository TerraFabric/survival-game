#pragma once
#include <engine/renderer/texture.h>
#include <engine/scene/scene.h>

// Where you play.
class WorldScene : public Scene {
public:
    WorldScene();
    void update(const Input& input, float seconds) override;

private:
    Texture zombie{ASSETS "zombie.png"};
};
