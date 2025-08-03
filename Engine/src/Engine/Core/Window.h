#pragma once

#include <GLFW/glfw3.h>

namespace Deli
{

class Window
{
public:
    static Window& Get();
    void Init(const char* title, int width, int height);
    void Shutdown();

    GLFWwindow* GetHandle() const
    {
        return m_Window;
    }

    void PollEvents();

    bool ShouldClose() const
    {
        return glfwWindowShouldClose(m_Window);
    }

    void GetFrameBufferSize(int* width, int* height) const;

private:
    Window() = default;
    GLFWwindow* m_Window = nullptr;
};

}  // namespace Deli
