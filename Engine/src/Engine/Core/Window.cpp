#include "Window.h"
#include <cstdio>
#include <iostream>
#include "GLFW/glfw3.h"

namespace Deli
{

Window& Window::Get()
{
    static Window instance;
    return instance;
}

void Window::Init(const char* title, int width, int height)
{
    glfwSetErrorCallback([](int error, const char* description) {
        std::cerr << "GLFW Error " << error << ": " << description << "\n";
    });
    if (!glfwInit()) {
        std::cerr << "Failed to Initialize GLFW \n";
        return;
    }

    // Create window with Vulkan context
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    m_Window = glfwCreateWindow(width, height, title, nullptr, nullptr);
    if (!m_Window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
    }
    if (!glfwVulkanSupported()) {
        printf("GLFW: Vulkan Not Supported\n");
        return;
    }
}

void Window::Shutdown()
{
    if (m_Window) {
        glfwDestroyWindow(m_Window);
    }
    glfwTerminate();
}

void Window::PollEvents()
{
    glfwPollEvents();
}

void Window::GetFrameBufferSize(int* width, int* height) const
{
    glfwGetFramebufferSize(m_Window, width, height);
}

}  // namespace Deli
