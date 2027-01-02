#include "vox/core/Application.h"

#include "vox/debug/Profiler.h"
#include "vox/scene/RenderScene.h"

#include <algorithm>
#include <utility>

namespace vox
{
    Application::Application(const ApplicationConfig& config)
        : m_DebugKey(config.debugKey), m_Assets(config.assetFolder)
    {
        m_Window = std::make_unique<Window>(config.width, config.height, config.title);
        m_Renderer = std::make_unique<Renderer>();
        m_UiRenderer = std::make_unique<UiRenderer>();
        m_UiTimer = std::make_unique<GraphicsTimer>("Interface");
        m_DebugMenu = std::make_unique<DebugMenu>(*m_Window); // after the window has connected its input, or it would hear nothing
    }

    void Application::Run(SceneManager::Builder firstScene)
    {
        m_Scenes.Load(std::move(firstScene));

        double last = glfwGetTime();
        while (m_Running && !m_Window->ShouldClose())
        {
            GetProfiler().BeginFrame();
            m_Window->PollEvents();
            Input input = m_Window->GetInput(); // a copy, for the systems
            m_DebugMenu->Begin(input, m_DebugKey);

            // Seconds since the last frame. Not more than this, or everything would jump after the game was paused.
            const double now = glfwGetTime();
            const float seconds = std::min(static_cast<float>(now - last), 0.1f);
            last = now;

            m_Scenes.ApplyLoad(m_Assets);
            Scene& scene = m_Scenes.GetCurrent();
            scene.Get<Input>() = input;
            scene.Get<Ui>().Begin(m_Window->GetFramebufferSize(), m_Window->GetInput().GetMouse());
            scene.Get<MouseRay>() = m_Renderer->GetMouseRay(m_Window->GetInput().GetMouse(), m_Window->GetFramebufferSize());
            UpdateScene(scene, seconds);
            DrawFrame(scene);
            WaitForScreen();
            GetProfiler().EndFrame();
        }
    }

    void Application::UpdateScene(Scene& scene, float seconds)
    {
        ProfileScope scope("Systems");
        scene.Update(seconds);
    }

    void Application::DrawFrame(Scene& scene)
    {
        ProfileScope scope("Draw");
        const glm::ivec2 size = m_Window->GetFramebufferSize();
        RenderScene(scene, *m_Renderer);
        m_Renderer->Draw(size);
        {
            ProfileScope ui("Interface"); // over the world
            m_UiTimer->Begin();
            m_UiRenderer->Draw(scene.Get<Ui>(), size);
            m_UiTimer->End();
        }
        m_DebugMenu->Draw();
    }

    // With VSync this is what is left of the frame. If the graphics card is behind, we wait for it here too
    void Application::WaitForScreen()
    {
        ProfileScope scope("Wait for the screen");
        m_Window->SwapBuffers();
    }
}
