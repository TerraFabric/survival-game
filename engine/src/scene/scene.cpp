#include "engine/scene/scene.h"
#include "engine/renderer/renderer.h"
#include "engine/scene/components.h"

void Scene::render(Renderer& renderer) {
    for (auto [entity, transform, model] : registry.view<Transform, Model>().each())
        renderer.drawMesh(*model.mesh, transform.position, transform.angle);
    for (auto [entity, transform, sprite] : registry.view<Transform, Sprite>().each())
        renderer.drawSprite(*sprite.texture, transform.position);
}
