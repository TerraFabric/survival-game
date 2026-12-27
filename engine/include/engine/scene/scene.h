#pragma once
#include <entt/entt.hpp>

class Input;
class Renderer;
class SceneManager;

// One part of the game, such as the menu or the world, with its own entities.
class Scene {
public:
    virtual ~Scene() = default;

    virtual void update(const Input& input, float seconds) = 0; // once per frame, with the time since the last one
    virtual void render(Renderer& renderer); // uses the scene's Camera, Sun, Fog and Wind, and draws every Model, Animator and Sprite

protected:
    entt::registry registry;        // holds the entities and their components
    SceneManager* scenes = nullptr; // to switch to another scene, set by SceneManager

private:
    friend class SceneManager;
};
