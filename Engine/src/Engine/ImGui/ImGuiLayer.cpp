#include "ImGuiLayer.h"
#include <vulkan/vulkan_core.h>
#include "Engine/Core/Layer.h"
#include "Engine/Core/Window.h"
#include "Engine/Renderer/VulkanRenderer.h"
#include "imgui.h"
#include "imgui_impl_glfw.h"

namespace Deli
{

ImGuiLayer::ImGuiLayer()
    : Layer("ImGuiLayer")
{}

void ImGuiLayer::OnAttach()
{
    VulkanRendererCreateInfo info {};
    VulkanRenderer::Get().Init(info);

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;  // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;   // Enable Gamepad Controls
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;      // Enable Docking
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;  // Enable Multi-Viewport / Platform Windows
    // io.ConfigViewportsNoAutoMerge = true;
    // io.ConfigViewportsNoTaskBarIcon = true;

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();
    // ImGui::StyleColorsLight();

    // When viewports are enabled we tweak WindowRounding/WindowBg
    // so platform windows can look identical to regular ones.
    ImGuiStyle& style = ImGui::GetStyle();
    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
        style.WindowRounding = 0.0f;
        style.Colors[ImGuiCol_WindowBg].w = 1.0f;
    }

    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForVulkan(Window::Get().GetHandle(), true);
    ImGui_ImplVulkan_InitInfo init_info = {};
    // init_info.ApiVersion = VK_API_VERSION_1_3;              // Pass in your value of
    // VkApplicationInfo::apiVersion, otherwise will default to header version.
    init_info.Instance = VulkanRenderer::Get().GetInstance();
    init_info.PhysicalDevice = VulkanRenderer::Get().GetPhysicalDevice();
    init_info.Device = VulkanRenderer::Get().GetDevice();
    init_info.QueueFamily = VulkanRenderer::Get().GetQueueFamily();
    init_info.Queue = VulkanRenderer::Get().GetQueue();
    init_info.PipelineCache = nullptr;  // Optional
    init_info.DescriptorPool = VulkanRenderer::Get().GetDescriptorPool();
    init_info.RenderPass = VulkanRenderer::Get().GetRenderpass();
    init_info.Subpass = 0;
    init_info.MinImageCount = VulkanRenderer::Get().GetMinImageCount();
    init_info.ImageCount = VulkanRenderer::Get().GetImageCount();
    init_info.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
    init_info.Allocator = nullptr;  // g_Allocator
    init_info.CheckVkResultFn = VulkanRenderer::CheckVkResult;
    ImGui_ImplVulkan_Init(&init_info);
}

void ImGuiLayer::OnDetach()
{
    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    VulkanRenderer::Get().Shutdown();
    Window::Get().Shutdown();
}

void ImGuiLayer::Begin()
{
    VulkanRenderer::Get().BeginFrame();
    // Start the Dear ImGui frame
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void ImGuiLayer::End()
{
    ImGuiIO& io = ImGui::GetIO();
    ImGui::Render();
    ImDrawData* main_draw_data = ImGui::GetDrawData();
    const bool main_is_minimized =
        (main_draw_data->DisplaySize.x <= 0.0f || main_draw_data->DisplaySize.y <= 0.0f);

    // Submit vulkan commands
    if (!main_is_minimized) {
        VulkanRenderer::Get().RenderDrawData(main_draw_data);
    }

    // Update and Render additional Platform Windows (viewports)
    if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
        ImGui::UpdatePlatformWindows();
        ImGui::RenderPlatformWindowsDefault();
    }

    // present the frame
    VulkanRenderer::Get().EndFrame();
}

void ImGuiLayer::OnImGuiRender()
{
    ImGuiIO& io = ImGui::GetIO();
    static bool show_demo_window = true;
    static bool show_another_window = true;
    ImGui::ShowDemoWindow(&show_demo_window);

    static float f = 0.0f;
    static int counter = 0;
    ImGui::Begin("Hello, world!");  // Create window called "Hello, world!" and append into it.
    ImGui::Text(
        "This is some useful text.");  // Display some text (you can use a format strings too)
    ImGui::Checkbox("Demo Window",
                    &show_demo_window);  // Edit bools storing our window open/close state
    ImGui::Checkbox("Another Window", &show_another_window);
    ImGui::SliderFloat("float", &f, 0.0f, 1.0f);  // Edit 1 float using a slider from 0.0f to 1.0f
    if (ImGui::Button("Button")) {
        counter++;
    }
    ImGui::SameLine();
    ImGui::Text("counter = %d", counter);
    ImGui::Text("Main Window PosXY: (%.2f, %.2f)",
                ImGui::GetMainViewport()->Pos.x,
                ImGui::GetMainViewport()->Pos.x);
    ImGui::Text("Window Viewport PosXY: (%.2f, %.2f)",
                ImGui::GetWindowViewport()->Pos.x,
                ImGui::GetWindowViewport()->Pos.y);
    ;
    ImGui::Text("Application average %.3f ms/frame (%.1f FPS)",
                1000.0f / io.Framerate,
                io.Framerate);
    ImGui::End();

    if (show_another_window) {
        ImGui::Begin("Another Window", &show_another_window);
        ImGui::Text("Hello from another window!");
        if (ImGui::Button("Close Me")) {
            show_another_window = false;
        }
        ImGui::End();
    }
}

void ImGuiLayer::OnEvent()
{}

}  // namespace Deli
