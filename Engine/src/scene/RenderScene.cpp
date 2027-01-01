#include "vox/scene/RenderScene.h"

#include "vox/scene/Components.h"
#include "vox/scene/Environment.h"

namespace vox
{
    void RenderScene(Scene& scene, Renderer& renderer)
    {
        const Environment& environment = scene.Get<Environment>();
        const Entity camera = environment.mainCamera;
        if (!camera.IsValid() || !camera.IsEnabled<Camera>()) return;

        renderer.SetCamera(camera.Get<Camera>(), camera.GetWorldMatrix());

        renderer.SetSun(environment.sun);
        renderer.SetSky(environment.sky);
        if (environment.fog.enabled)
        {
            const Entity from = environment.fog.from;
            renderer.SetFog(environment.fog, from.IsValid() ? from.GetWorldPosition() : camera.GetWorldPosition());
        }

        for (auto [entity, light] : scene.Each<Light>())
            renderer.AddLight(light, entity.GetWorldMatrix());

        for (auto [entity, transform, renderable] : scene.Each<Transform, MeshRenderer>())
        {
            if (renderable.mesh)
            {
                renderer.AddToDraw(*renderable.mesh, entity.GetWorldMatrix(), renderable.edgeLines, renderable.castsShadows, renderable.highlight);
            }
        }
    }
}
