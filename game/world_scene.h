#pragma once
#include <engine/renderer/mesh.h>
#include <engine/renderer/texture.h>
#include <engine/scene/scene.h>

// Where you play.
class WorldScene : public Scene {
public:
    WorldScene();
    void update(const Input& input, float seconds) override;
    void render(Renderer& renderer) override;

private:
    Mesh person;
    Texture grass{ASSETS "grass.png"};
};
