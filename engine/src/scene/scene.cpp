#include "engine/scene/scene.h"
#include "engine/animation/animator.h"
#include "engine/renderer/renderer.h"
#include "engine/scene/components.h"

glm::vec3 Scene::shownPosition(entt::entity entity) const {
    glm::vec3 position = registry.get<Transform>(entity).position;
    const Previous* previous = registry.try_get<Previous>(entity);
    return previous ? glm::mix(previous->position, position, blend) : position;
}

void Scene::render(Renderer& renderer) {
    for (auto [entity, transform, camera] : registry.view<Transform, Camera>().each())
        renderer.setCamera(camera, transform.position);
    for (auto [entity, sun] : registry.view<Sun>().each())
        renderer.setSun(sun);
    for (auto [entity, fog] : registry.view<Fog>().each())
        renderer.setFog(fog);
    for (auto [entity, wind] : registry.view<Wind>().each())
        renderer.setWind(wind);

    for (auto [entity, transform, model] : registry.view<Transform, Model>().each())
        renderer.drawMesh(*model.mesh, shownPosition(entity), transform.angles, model.edgeLines, model.castsShadow,
                          model.hidesCharacters);
    for (auto [entity, transform, animator] : registry.view<Transform, Animator>().each())
        if (!animator.matrices.empty()) renderer.drawAnimated(*animator.model, animator.matrices, shownPosition(entity), transform.angles,
                                                                      animator.silhouette);
    for (auto [entity, transform, sprite] : registry.view<Transform, Sprite>().each())
        renderer.drawSprite(*sprite.texture, transform.position);
}
