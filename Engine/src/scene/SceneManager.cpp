#include "vox/scene/SceneManager.h"

#include "vox/platform/Input.h"
#include "vox/scene/Environment.h"
#include "vox/ui/Ui.h"
#include "vox/scene/Raycast.h"

#include <utility>

namespace vox
{
    std::unique_ptr<Scene> SceneManager::CreateScene()
    {
        auto scene = std::make_unique<Scene>();
        scene->Add<Environment>();
        scene->Add<Input>();
        scene->Add<MouseRay>();
        scene->Add<Ui>();
        return scene;
    }

    void SceneManager::ApplyLoad(Assets& assets)
    {
        if (!m_Next) return;
        const Builder build = std::exchange(m_Next, nullptr);
        m_Current = CreateScene(); // deletes the old one
        build(*m_Current, *this, assets);
        assets.RemoveUnused(); // only now, so what both scenes use is not loaded again
    }
}
