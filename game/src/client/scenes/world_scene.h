#pragma once
#include "client/ui/hud.h"
#include "client/world/grass.h"
#include "client/inventory/inventory_screen.h"
#include "shared/items.h"
#include "client/inventory/world_pointer.h"
#include "client/world/props.h"
#include <engine/animation/animated_model.h>
#include <engine/renderer/mesh.h>
#include <engine/renderer/texture.h>
#include <engine/scene/scene.h>

// Where you play: a field with a windmill and a dirt path.
class WorldScene : public Scene {
public:
    WorldScene();
    void update(const Input& input, float seconds) override;
    void render(Renderer& renderer) override;

private:
    static constexpr float mapSize = 64; // units, around the middle of the world

    entt::entity add(const Mesh& mesh, glm::vec3 position, float angle = 0);
    entt::entity addPlant(const Mesh& mesh, glm::vec3 position, float angle = 0); // without edge lines
    void addTree(glm::vec3 position, float angle = 0);
    void addFence(glm::vec3 position, float angle = 0);
    entt::entity addItem(const ItemType& type, int count); // nowhere yet, put it somewhere right after
    void addThingsToCarry();

    entt::entity player;

    Hud hud;
    InventoryScreen inventory;
    WorldPointer pointer;
    ItemTypes itemTypes;
    AnimatedModel matt{ASSETS "matt/matt.glb", 1.3f}; // about 30 pixels tall
    Mesh windmill{makeWindmill()};
    Mesh wheel{makeWindmillWheel()};
    Mesh fence{makeFence()};
    Mesh tree{makeTree({0.27f, 0.42f, 0.30f})};
    Mesh bush{makeBush({0.36f, 0.50f, 0.27f})};
    Mesh darkBush{makeBush({0.17f, 0.29f, 0.28f})};
    Mesh crate{makeCrate()};
    Image groundImage{ASSETS "ground.png"}; // painted in one piece, for the whole map
    Texture ground{groundImage};
    Mesh grass{makeGrass(groundImage, mapSize)};
};
