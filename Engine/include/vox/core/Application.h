#pragma once

#include <string>

#include "vox/assets/Assets.h"
#include "vox/debug/DebugMenu.h"
#include "vox/platform/Window.h"
#include "vox/rendering/GraphicsTimer.h"
#include "vox/rendering/Renderer.h"
#include "vox/ui/UiRenderer.h"
#include "vox/scene/Components.h"
#include "vox/scene/Environment.h"
#include "vox/scene/SceneManager.h"

namespace vox
{
    class Application
    {
    public:
        struct ApplicationConfig
        {
            int width = 1360;
            int height = 768;
            std::string title = "Vox Engine";
            std::string assetFolder = "assets"; // where the paths of Assets start
            Key debugKey = Key::F1;             // opens and closes the DebugMenu
        };

        Application(const ApplicationConfig& config = ApplicationConfig());
        ~Application() = default;

        void Run(SceneManager::Builder firstScene); // until the window is closed

    private:
        void UpdateScene(Scene& scene, float seconds);
        void DrawFrame(Scene& scene);
        void WaitForScreen();

        std::unique_ptr<Window> m_Window;
        std::unique_ptr<Renderer> m_Renderer;
        std::unique_ptr<UiRenderer> m_UiRenderer;
        std::unique_ptr<GraphicsTimer> m_UiTimer;
        std::unique_ptr<DebugMenu> m_DebugMenu;
        Key m_DebugKey;
        Assets m_Assets; // this and the scenes after the window, so the meshes are deleted while OpenGL still exists
        SceneManager m_Scenes;
        bool m_Running = true;
    };
}