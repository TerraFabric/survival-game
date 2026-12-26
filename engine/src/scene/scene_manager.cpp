#include "engine/scene/scene_manager.h"
#include "engine/renderer/renderer.h"

void SceneManager::change(std::unique_ptr<Scene> scene) {
    next = std::move(scene);
    next->scenes = this;
}

void SceneManager::update(const Input& input, float seconds) {
    if (next) current = std::move(next); // the old scene and its entities are deleted here
    if (current) current->update(input, seconds);
}

void SceneManager::render(Renderer& renderer) {
    if (!current) return;
    renderer.setCamera(current->camera);
    current->render(renderer);
}
