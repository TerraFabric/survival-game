#include "engine/scene/scene.h"
#include "engine/animation/animator.h"
#include "engine/renderer/renderer.h"
#include "engine/scene/components.h"

void Scene::render(Renderer& renderer) {
    for (auto [entity, transform, camera] : registry.view<Transform, Camera>().each())
        renderer.setCamera(camera, transform.position);
    for (auto [entity, sun] : registry.view<Sun>().each())
        renderer.setSun(sun);
    for (auto [entity, fog] : registry.view<Fog>().each())
        renderer.setFog(fog);
    for (auto [entity, wind] : registry.view<Wind>().each())
        renderer.setWind(wind);
    for (auto [entity, transform, sight] : registry.view<Transform, Sight>().each())
        renderer.setSight(sight, transform.position);

    for (auto [entity, transform, model] : registry.view<Transform, Model>().each()) {
        renderer.drawMesh(*model.mesh, transform.position, transform.angles, model.edgeLines, model.castsShadow,
                          model.hidesCharacters, model.facesCamera, glm::mat4(1), model.visibleTo);
        if (model.glass) renderer.drawGlass(*model.glass, transform.position, transform.angles, model.visibleTo);
    }
    for (auto [entity, transform, preview] : registry.view<Transform, Preview>().each())
        renderer.drawPreview(*preview.mesh, transform.position, transform.angles, preview.color);
    for (auto [entity, own, animator] : registry.view<Transform, Animator>().each()) {
        if (animator.hidden) continue;
        const Transform& transform = animator.drawnAt ? *animator.drawnAt : own;
        if (!animator.matrices.empty()) renderer.drawAnimated(*animator.model, animator.matrices, transform.position, transform.angles,
                                                              animator.parts, animator.silhouette);
    }
    for (auto [entity, attached, model] : registry.view<Attached, Model>().each()) {
        if (!registry.valid(attached.to)) continue; // such as a player who just left
        const Animator& animator = registry.get<Animator>(attached.to);
        if (animator.hidden) continue;
        const Transform& transform = animator.drawnAt ? *animator.drawnAt : registry.get<Transform>(attached.to);
        if (!animator.matrices.empty()) renderer.drawMesh(*model.mesh, transform.position, transform.angles, model.edgeLines, model.castsShadow,
                                                          false, false, animator.matrices[attached.bone] * attached.place);
    }
    for (auto [entity, transform, sprite] : registry.view<Transform, Sprite>().each())
        renderer.drawSprite(*sprite.texture, transform.position);
    renderer.drawParticles(particles);
}
