#pragma once

#include <vulkan/vulkan_core.h>
#include <cstdint>
#include "imgui.h"
#include "imgui_impl_vulkan.h"

namespace Deli
{

struct VulkanRendererCreateInfo
{
    const char* appName = "Deli App";
    int width = 1280;
    int height = 720;
};

static bool IsExtensionAvailable(const ImVector<VkExtensionProperties>& properties,
                                 const char* extension)
{
    for (const VkExtensionProperties& p : properties) {
        if (strcmp(p.extensionName, extension) == 0) {
            return true;
        }
    }
    return false;
};

class VulkanRenderer
{
public:
    static VulkanRenderer& Get();
    static void CheckVkResult(VkResult err);
    void Init(const VulkanRendererCreateInfo& info);
    void Shutdown();
    void BeginFrame();
    void EndFrame();
    void RenderDrawData(ImDrawData* draw_data);

    VkInstance GetInstance() const
    {
        return m_Instance;
    };

    VkPhysicalDevice GetPhysicalDevice() const
    {
        return m_PhysicalDevice;
    }

    VkDevice GetDevice() const
    {
        return m_Device;
    }

    VkQueue GetQueue() const
    {
        return m_Queue;
    }

    uint32_t GetQueueFamily() const
    {
        return m_QueueFamily;
    }

    VkDescriptorPool GetDescriptorPool() const
    {
        return m_DescriptorPool;
    }

    VkRenderPass GetRenderpass() const
    {
        return m_MainWindowData.RenderPass;
    }

    uint32_t GetMinImageCount() const
    {
        return m_MinImageCount;
    }

    uint32_t GetImageCount() const
    {
        return m_MainWindowData.ImageCount;
    }

private:
    VulkanRenderer() = default;
    void SetupVulkan(ImVector<const char*>& extensions);
    void CreateSurface();
    void SetupVulkanWindow(int width, int height);
    void CleanupVulkanWindow();
    void FrameRender(ImDrawData* draw_data);
    void FramePresent();

private:
    VkAllocationCallbacks* m_Allocator = nullptr;
    VkInstance m_Instance = VK_NULL_HANDLE;
    VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE;
    VkDevice m_Device = VK_NULL_HANDLE;
    uint32_t m_QueueFamily = (uint32_t)-1;
    VkQueue m_Queue = VK_NULL_HANDLE;
    VkPipelineCache m_PipelineCache = VK_NULL_HANDLE;
    VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE;
    ImGui_ImplVulkanH_Window m_MainWindowData;
    uint32_t m_MinImageCount = 2;
    bool m_SwapChainRebuild = false;
    VkSurfaceKHR m_Surface = VK_NULL_HANDLE;
    ImVec4 m_ClearColor = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);
};

}  // namespace Deli
