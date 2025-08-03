#include "Application.h"
#include <cstdio>
#include <filesystem>
#include "Engine/Core/Layer.h"

namespace Deli
{

Application* Application::s_Instance = nullptr;

Application::Application(const ApplicationSpec& spec)
{
    s_Instance = this;
    if (!m_Specification.WorkingDir.empty()) {
        std::filesystem::current_path(m_Specification.WorkingDir);
    }

    m_ImGuiLayer = new ImGuiLayer();
    PushOverlay(m_ImGuiLayer);
    printf("Constructor\n");
}

Application::~Application()
{
    printf("Destructor\n");
}

void Application::Run()
{
    while (m_Running) {
        if (!m_Minimized) {
            {
                for (Layer* layer : m_LayerStack) {
                    layer->OnUpdate();
                }
            }
            m_ImGuiLayer->Begin();
            {
                for (Layer* layer : m_LayerStack) {
                    layer->OnImGuiRender();
                }
            }
            m_ImGuiLayer->End();
        }
    }
}

void Application::PushOverlay(Layer* overlay)
{
    m_LayerStack.PushOverlay(overlay);
    overlay->OnAttach();
}

}  // namespace Deli
