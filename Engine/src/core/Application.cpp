#include "vox/core/Application.h"

#include "vox/scene/RenderScene.h"

#include <algorithm>
#include <utility>

namespace vox
{
    Application::Application(const ApplicationConfig& config)
        : m_Assets(config.assetFolder)
    {
        m_Window = std::make_unique<Window>(config.width, config.height, config.title);
        m_Renderer = std::make_unique<Renderer>();
        m_UiRenderer = std::make_unique<UiRenderer>();
    }

    void Application::Run(SceneManager::Builder firstScene)
    {
        m_Scenes.Load(std::move(firstScene));

        double last = glfwGetTime();
        while (m_Running && !m_Window->ShouldClose())
        {
            m_Window->PollEvents();

            // Seconds since the last frame. Not more than this, or everything would jump after the game was paused.
            const double now = glfwGetTime();
            const float seconds = std::min(static_cast<float>(now - last), 0.1f);
            last = now;

            m_Scenes.ApplyLoad(m_Assets);
            Scene& scene = m_Scenes.GetCurrent();
            scene.Get<Input>() = m_Window->GetInput(); // a copy, for the systems
            scene.Get<Ui>().Begin(m_Window->GetFramebufferSize(), m_Window->GetInput().GetMouse());
            scene.Get<MouseRay>() = m_Renderer->GetMouseRay(m_Window->GetInput().GetMouse(), m_Window->GetFramebufferSize());
            scene.Update(seconds);
            RenderScene(scene, *m_Renderer);

            m_Renderer->Draw(m_Window->GetFramebufferSize());
            m_UiRenderer->Draw(scene.Get<Ui>(), m_Window->GetFramebufferSize()); // over the world
            m_Window->SwapBuffers();
        }
    }
}