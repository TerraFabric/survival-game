#pragma once
#include "client/inventory/inventory_screen.h"
#include "client/inventory/world_pointer.h"
#include "client/ui/hud.h"
#include "client/world/grass.h"
#include "client/world/looks.h"
#include "shared/components.h"
#include <engine/renderer/texture.h>
#include <engine/scene/scene.h>

// Where you play: shows the world, and turns the keyboard and mouse into what the player does.
class WorldScene : public Scene {
public:
    WorldScene();
    void update(const Input& input, float seconds) override;
    void render(Renderer& renderer) override;

private:
    entt::entity player;

    Hud hud;
    InventoryScreen inventory;
    WorldPointer pointer;
    Looks looks;
    Image groundImage{ASSETS "ground.png"}; // painted in one piece, for the whole map
    Texture ground{groundImage};
    Mesh grass{makeGrass(groundImage, mapSize)};
};
