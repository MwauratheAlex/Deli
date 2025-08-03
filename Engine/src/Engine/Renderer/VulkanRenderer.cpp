#include "VulkanRenderer.h"
#include <vulkan/vulkan_core.h>
#include <cstdio>
#include <cstdlib>
#include "Engine/Core/Window.h"
#include "imgui.h"

namespace Deli
{

VulkanRenderer& VulkanRenderer::Get()
{
    static VulkanRenderer instance;
    return instance;
}

void VulkanRenderer::Init(const VulkanRendererCreateInfo& info)
{
    Window::Get().Init(info.appName, info.width, info.height);

    uint32_t extensions_count = 0;
    const char** glfw_extensions = glfwGetRequiredInstanceExtensions(&extensions_count);
    ImVector<const char*> extensions;
    for (uint32_t i = 0; i < extensions_count; i++) {
        extensions.push_back(glfw_extensions[i]);
    }
    SetupVulkan(extensions);

    // Create Window Surface
    CreateSurface();
    SetupVulkanWindow(info.width, info.height);
}

void VulkanRenderer::BeginFrame()
{
    Window::Get().PollEvents();
    if (Window::Get().ShouldClose()) {
        return;
    }

    int w, h;
    Window::Get().GetFrameBufferSize(&w, &h);
    if (w > 0 && h > 0
        && (m_SwapChainRebuild || m_MainWindowData.Width != w || m_MainWindowData.Height != h)) {
        ImGui_ImplVulkan_SetMinImageCount(m_MinImageCount);
        ImGui_ImplVulkanH_CreateOrResizeWindow(m_Instance,
                                               m_PhysicalDevice,
                                               m_Device,
                                               &m_MainWindowData,
                                               m_QueueFamily,
                                               m_Allocator,
                                               w,
                                               h,
                                               m_MinImageCount);
        m_MainWindowData.FrameIndex = 0;
        m_SwapChainRebuild = false;
    }
}

void VulkanRenderer::EndFrame()
{
    FramePresent();
}

void VulkanRenderer::CreateSurface()
{
    VkResult err =
        glfwCreateWindowSurface(m_Instance, Window::Get().GetHandle(), m_Allocator, &m_Surface);
    CheckVkResult(err);
}

void VulkanRenderer::SetupVulkan(ImVector<const char*>& instance_extensions)
{
    VkResult err;

    // Create Vulkan Instance
    {
        VkInstanceCreateInfo create_info = {};
        create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;

        // Enumerate available extensions
        uint32_t properties_count;
        ImVector<VkExtensionProperties> properties;
        vkEnumerateInstanceExtensionProperties(nullptr, &properties_count, nullptr);
        properties.resize(properties_count);
        err = vkEnumerateInstanceExtensionProperties(nullptr, &properties_count, properties.Data);
        CheckVkResult(err);

        // Enable required extensions
        if (IsExtensionAvailable(properties,
                                 VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME)) {
            instance_extensions.push_back(VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME);
        }
#ifdef VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME
        if (IsExtensionAvailable(properties, VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME)) {
            instance_extensions.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
            create_info.flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
        }
#endif

        // Create Vulkan Instance
        create_info.enabledExtensionCount = (uint32_t)instance_extensions.Size;
        create_info.ppEnabledExtensionNames = instance_extensions.Data;
        err = vkCreateInstance(&create_info, m_Allocator, &m_Instance);
        CheckVkResult(err);
    }

    // Select Physical Device (GPU)
    m_PhysicalDevice = ImGui_ImplVulkanH_SelectPhysicalDevice(m_Instance);
    IM_ASSERT(m_PhysicalDevice != VK_NULL_HANDLE);

    // Select graphics queue family
    m_QueueFamily = ImGui_ImplVulkanH_SelectQueueFamilyIndex(m_PhysicalDevice);
    IM_ASSERT(m_QueueFamily != (uint32_t)-1);

    // Create Logical Device (with 1 queue)
    {
        ImVector<const char*> device_extensions;
        device_extensions.push_back("VK_KHR_swapchain");

        // Enumerate physical device extension
        uint32_t properties_count;
        ImVector<VkExtensionProperties> properties;
        vkEnumerateDeviceExtensionProperties(m_PhysicalDevice, nullptr, &properties_count, nullptr);
        properties.resize(properties_count);
        vkEnumerateDeviceExtensionProperties(m_PhysicalDevice,
                                             nullptr,
                                             &properties_count,
                                             properties.Data);
#ifdef VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME
        if (IsExtensionAvailable(properties, VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME)) {
            device_extensions.push_back(VK_KHR_PORTABILITY_SUBSET_EXTENSION_NAME);
        }
#endif

        const float queue_priority[] = {1.0f};
        VkDeviceQueueCreateInfo queue_info[1] = {};
        queue_info[0].sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queue_info[0].queueFamilyIndex = m_QueueFamily;
        queue_info[0].queueCount = 1;
        queue_info[0].pQueuePriorities = queue_priority;
        VkDeviceCreateInfo create_info = {};
        create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        create_info.queueCreateInfoCount = sizeof(queue_info) / sizeof(queue_info[0]);
        create_info.pQueueCreateInfos = queue_info;
        create_info.enabledExtensionCount = (uint32_t)device_extensions.Size;
        create_info.ppEnabledExtensionNames = device_extensions.Data;
        err = vkCreateDevice(m_PhysicalDevice, &create_info, m_Allocator, &m_Device);
        CheckVkResult(err);
        vkGetDeviceQueue(m_Device, m_QueueFamily, 0, &m_Queue);
    }

    // Create Descriptor Pool
    // If you wish to load e.g. additional textures you may need to alter pools sizes and maxSets.
    {
        VkDescriptorPoolSize pool_sizes[] = {
            {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
             IMGUI_IMPL_VULKAN_MINIMUM_IMAGE_SAMPLER_POOL_SIZE},
        };
        VkDescriptorPoolCreateInfo pool_info = {};
        pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        pool_info.maxSets = 0;
        for (VkDescriptorPoolSize& pool_size : pool_sizes) {
            pool_info.maxSets += pool_size.descriptorCount;
        }
        pool_info.poolSizeCount = (uint32_t)IM_ARRAYSIZE(pool_sizes);
        pool_info.pPoolSizes = pool_sizes;
        err = vkCreateDescriptorPool(m_Device, &pool_info, m_Allocator, &m_DescriptorPool);
        CheckVkResult(err);
    }
}

void VulkanRenderer::SetupVulkanWindow(int width, int height)
{
    m_MainWindowData.Surface = m_Surface;

    // Check for WSI support
    VkBool32 res;
    vkGetPhysicalDeviceSurfaceSupportKHR(m_PhysicalDevice,
                                         m_QueueFamily,
                                         m_MainWindowData.Surface,
                                         &res);
    if (res != VK_TRUE) {
        fprintf(stderr, "Error no WSI support on physical device 0\n");
        exit(-1);
    }

    // Select Surface Format
    const VkFormat requestSurfaceImageFormat[] = {VK_FORMAT_B8G8R8A8_UNORM,
                                                  VK_FORMAT_R8G8B8A8_UNORM,
                                                  VK_FORMAT_B8G8R8_UNORM,
                                                  VK_FORMAT_R8G8B8_UNORM};
    const VkColorSpaceKHR requestSurfaceColorSpace = VK_COLORSPACE_SRGB_NONLINEAR_KHR;
    m_MainWindowData.SurfaceFormat =
        ImGui_ImplVulkanH_SelectSurfaceFormat(m_PhysicalDevice,
                                              m_MainWindowData.Surface,
                                              requestSurfaceImageFormat,
                                              (size_t)IM_ARRAYSIZE(requestSurfaceImageFormat),
                                              requestSurfaceColorSpace);

    // Select Present Mode
#ifdef APP_USE_UNLIMITED_FRAME_RATE
    VkPresentModeKHR present_modes[] = {VK_PRESENT_MODE_MAILBOX_KHR,
                                        VK_PRESENT_MODE_IMMEDIATE_KHR,
                                        VK_PRESENT_MODE_FIFO_KHR};
#else
    VkPresentModeKHR present_modes[] = {VK_PRESENT_MODE_FIFO_KHR};
#endif
    m_MainWindowData.PresentMode = ImGui_ImplVulkanH_SelectPresentMode(m_PhysicalDevice,
                                                                       m_MainWindowData.Surface,
                                                                       &present_modes[0],
                                                                       IM_ARRAYSIZE(present_modes));
    // printf("[vulkan] Selected PresentMode = %d\n", wd->PresentMode);

    // Create SwapChain, RenderPass, Framebuffer, etc.
    IM_ASSERT(m_MinImageCount >= 2);
    ImGui_ImplVulkanH_CreateOrResizeWindow(m_Instance,
                                           m_PhysicalDevice,
                                           m_Device,
                                           &m_MainWindowData,
                                           m_QueueFamily,
                                           m_Allocator,
                                           width,
                                           height,
                                           m_MinImageCount);
}

void VulkanRenderer::CheckVkResult(VkResult err)
{
    if (err == VK_SUCCESS) {
        return;
    }
    fprintf(stderr, "[vulkan] Error: VkResult = %d\n", err);
    if (err < 0) {
        abort();
    }
}

void VulkanRenderer::CleanupVulkanWindow()
{
    ImGui_ImplVulkanH_DestroyWindow(m_Instance, m_Device, &m_MainWindowData, m_Allocator);
}

void VulkanRenderer::FrameRender(ImDrawData* draw_data)
{
    VkSemaphore image_acquired_semaphore =
        m_MainWindowData.FrameSemaphores[m_MainWindowData.SemaphoreIndex].ImageAcquiredSemaphore;
    VkSemaphore render_complete_semaphore =
        m_MainWindowData.FrameSemaphores[m_MainWindowData.SemaphoreIndex].RenderCompleteSemaphore;
    VkResult err = vkAcquireNextImageKHR(m_Device,
                                         m_MainWindowData.Swapchain,
                                         UINT64_MAX,
                                         image_acquired_semaphore,
                                         VK_NULL_HANDLE,
                                         &m_MainWindowData.FrameIndex);
    if (err == VK_ERROR_OUT_OF_DATE_KHR || err == VK_SUBOPTIMAL_KHR) {
        m_SwapChainRebuild = true;
    }
    if (err == VK_ERROR_OUT_OF_DATE_KHR) {
        return;
    }
    if (err != VK_SUBOPTIMAL_KHR) {
        CheckVkResult(err);
    }

    ImGui_ImplVulkanH_Frame* fd = &m_MainWindowData.Frames[m_MainWindowData.FrameIndex];
    {
        err = vkWaitForFences(m_Device,
                              1,
                              &fd->Fence,
                              VK_TRUE,
                              UINT64_MAX);  // wait indefinitely instead of periodically checking
        CheckVkResult(err);

        err = vkResetFences(m_Device, 1, &fd->Fence);
        CheckVkResult(err);
    }
    {
        err = vkResetCommandPool(m_Device, fd->CommandPool, 0);
        CheckVkResult(err);
        VkCommandBufferBeginInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        info.flags |= VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        err = vkBeginCommandBuffer(fd->CommandBuffer, &info);
        CheckVkResult(err);
    }
    {
        VkRenderPassBeginInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        info.renderPass = m_MainWindowData.RenderPass;
        info.framebuffer = fd->Framebuffer;
        info.renderArea.extent.width = m_MainWindowData.Width;
        info.renderArea.extent.height = m_MainWindowData.Height;
        info.clearValueCount = 1;
        info.pClearValues = &m_MainWindowData.ClearValue;
        vkCmdBeginRenderPass(fd->CommandBuffer, &info, VK_SUBPASS_CONTENTS_INLINE);
    }

    // Record dear imgui primitives into command buffer
    ImGui_ImplVulkan_RenderDrawData(draw_data, fd->CommandBuffer);

    // Submit command buffer
    vkCmdEndRenderPass(fd->CommandBuffer);
    {
        VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSubmitInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        info.waitSemaphoreCount = 1;
        info.pWaitSemaphores = &image_acquired_semaphore;
        info.pWaitDstStageMask = &wait_stage;
        info.commandBufferCount = 1;
        info.pCommandBuffers = &fd->CommandBuffer;
        info.signalSemaphoreCount = 1;
        info.pSignalSemaphores = &render_complete_semaphore;

        err = vkEndCommandBuffer(fd->CommandBuffer);
        CheckVkResult(err);
        err = vkQueueSubmit(m_Queue, 1, &info, fd->Fence);
        CheckVkResult(err);
    }
}

void VulkanRenderer::FramePresent()
{
    if (m_SwapChainRebuild) {
        return;
    }
    VkSemaphore render_complete_semaphore =
        m_MainWindowData.FrameSemaphores[m_MainWindowData.SemaphoreIndex].RenderCompleteSemaphore;
    VkPresentInfoKHR info = {};
    info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    info.waitSemaphoreCount = 1;
    info.pWaitSemaphores = &render_complete_semaphore;
    info.swapchainCount = 1;
    info.pSwapchains = &m_MainWindowData.Swapchain;
    info.pImageIndices = &m_MainWindowData.FrameIndex;
    VkResult err = vkQueuePresentKHR(m_Queue, &info);
    if (err == VK_ERROR_OUT_OF_DATE_KHR || err == VK_SUBOPTIMAL_KHR) {
        m_SwapChainRebuild = true;
    }
    if (err == VK_ERROR_OUT_OF_DATE_KHR) {
        return;
    }
    if (err != VK_SUBOPTIMAL_KHR) {
        CheckVkResult(err);
    }
    // Now we can use the next set of semaphores
    m_MainWindowData.SemaphoreIndex =
        (m_MainWindowData.SemaphoreIndex + 1) % m_MainWindowData.SemaphoreCount;
}

void VulkanRenderer::RenderDrawData(ImDrawData* draw_data)
{
    const bool main_is_minimized =
        (draw_data->DisplaySize.x <= 0.0f || draw_data->DisplaySize.y <= 0.0f);
    m_MainWindowData.ClearValue.color.float32[0] = m_ClearColor.x * m_ClearColor.w;
    m_MainWindowData.ClearValue.color.float32[1] = m_ClearColor.y * m_ClearColor.w;
    m_MainWindowData.ClearValue.color.float32[2] = m_ClearColor.z * m_ClearColor.w;
    m_MainWindowData.ClearValue.color.float32[3] = m_ClearColor.w;
    if (!main_is_minimized) {
        FrameRender(draw_data);
    }
}

void VulkanRenderer::Shutdown()
{
    VkResult err = vkDeviceWaitIdle(m_Device);
    CheckVkResult(err);

    vkDestroyDescriptorPool(m_Device, m_DescriptorPool, m_Allocator);
    vkDestroyDevice(m_Device, m_Allocator);
    vkDestroyInstance(m_Instance, m_Allocator);
}

}  // namespace Deli
