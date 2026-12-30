#pragma once

#include "vox/assets/Assets.h"
#include "vox/scene/Scene.h"

#include <functional>
#include <memory>
#include <utility>

namespace vox
{
    // Runs one scene at a time. It gives each one an Environment and an Input, which scene.Get finds.
    class SceneManager
    {
    public:
        // Fills a new scene with its entities and systems.
        using Builder = std::function<void(Scene &, SceneManager &, Assets &)>;

        // The switch happens at the start of the next frame, so a system can safely ask for it.
        void Load(Builder builder) { m_Next = std::move(builder); }

        // Application calls these.
        void ApplyLoad(Assets &assets);
        Scene &GetCurrent() { return *m_Current; }

    private:
        static std::unique_ptr<Scene> CreateScene();

        std::unique_ptr<Scene> m_Current = CreateScene(); // empty until the first Load
        Builder m_Next;
    };
}
