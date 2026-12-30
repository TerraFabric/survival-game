#pragma once

#include "vox/rendering/Renderer.h"
#include "vox/scene/Scene.h"

namespace vox
{
    // Draws a scene as its main camera sees it. It needs an Environment.
    void RenderScene(Scene& scene, Renderer& renderer);
}
