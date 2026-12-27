#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>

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
    glm::vec3 shownPosition(entt::entity entity) const; // where it is drawn, which needs a Transform

    entt::registry registry;        // holds the entities and their components
    float blend = 1;                // for a world that updates less often than the screen: 0 draws things at their
                                    // Previous position, 1 at their Transform, and 0.5 halfway
    SceneManager* scenes = nullptr; // to switch to another scene, set by SceneManager

private:
    friend class SceneManager;
};
