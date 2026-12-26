#pragma once
#include "engine/renderer/camera.h"
#include <entt/entt.hpp>

class Input;
class Renderer;
class SceneManager;

// One part of the game, such as the menu or the world, with its own entities.
class Scene {
public:
    virtual ~Scene() = default;

    virtual void update(const Input& input, float seconds) = 0; // once per frame, with the time since the last one
    virtual void render(Renderer& renderer); // draws every entity that has a Transform and a Model or Sprite

protected:
    entt::registry registry;        // holds the entities and their components
    Camera camera;
    SceneManager* scenes = nullptr; // to switch to another scene, set by SceneManager

private:
    friend class SceneManager;
};
