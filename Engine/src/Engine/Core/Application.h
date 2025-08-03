#pragma once
#include "Engine/Core/Layer.h"
#include "Engine/Core/LayerStack.h"
#include "Engine/ImGui/ImGuiLayer.h"

#include <string>
int main(int argc, char** argv);

namespace Deli
{

struct ApplicationCmdLineArgs
{
    int Count = 0;
    char** Args = nullptr;

    const char* operator[](int index) const
    {
        return Args[index];
    };
};

struct ApplicationSpec
{
    std::string Name = "Deli Application";
    std::string WorkingDir;
    ApplicationCmdLineArgs CmdLineArgs;
};

class Application
{
public:
    Application(const ApplicationSpec& specs);
    virtual ~Application();
    void PushLayer(Layer* layer);
    void PushOverlay(Layer* overlay);

    ImGuiLayer* GetImGuiLayer()
    {
        return m_ImGuiLayer;
    }

private:
    void Run();
    bool OnWindowClose();
    bool OnWindowResize();

private:
    ApplicationSpec m_Specification;
    ImGuiLayer* m_ImGuiLayer;
    bool m_Running = true;
    bool m_Minimized = false;
    LayerStack m_LayerStack;
    float m_lastFrameTime = 0.0f;

private:
    static Application* s_Instance;
    friend int ::main(int argc, char** argv);
};

// implemented by CLIENT
Application* CreateApplication(ApplicationCmdLineArgs args);

}  // namespace Deli
