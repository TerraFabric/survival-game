#include "controls/Controls.h"

static vox::Key GetKey(vox::Scene& scene, Action action)
{
    return scene.Get<Controls>().keys[int(action)];
}

// Is the key for a text now?
static bool IsForText(vox::Scene& scene, vox::Key key)
{
    return scene.Get<Controls>().typing && key < vox::Key::Escape; // all below it make a letter, a number or a sign
}

void AddControls(vox::Scene& scene)
{
    scene.Add<Controls>();
}

std::string GetKeyName(vox::Scene& scene, Action action)
{
    return vox::GetKeyName(GetKey(scene, action));
}

bool IsDown(vox::Scene& scene, Action action)
{
    const vox::Key key = GetKey(scene, action);
    return !IsForText(scene, key) && scene.Get<vox::Input>().IsDown(key);
}

bool WasPressed(vox::Scene& scene, Action action)
{
    const vox::Key key = GetKey(scene, action);
    return !IsForText(scene, key) && scene.Get<vox::Input>().WasPressed(key);
}

bool WasReleased(vox::Scene& scene, Action action)
{
    return scene.Get<vox::Input>().WasReleased(GetKey(scene, action));
}
