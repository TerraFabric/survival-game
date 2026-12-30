#include "controls/Controls.h"

static vox::Key GetKey(vox::Scene& scene, Action action)
{
    return scene.Get<Controls>().keys[int(action)];
}

void AddControls(vox::Scene& scene)
{
    scene.Add<Controls>();
}

bool IsDown(vox::Scene& scene, Action action)
{
    return scene.Get<vox::Input>().IsDown(GetKey(scene, action));
}

bool WasPressed(vox::Scene& scene, Action action)
{
    return scene.Get<vox::Input>().WasPressed(GetKey(scene, action));
}

bool WasReleased(vox::Scene &scene, Action action)
{
    return scene.Get<vox::Input>().WasReleased(GetKey(scene, action));
}
