add_subdirectory(vendor)
find_package(Vulkan REQUIRED)

set(engine_path "src/Engine")
set(engine_core_path "${engine_path}/Core")
set(engine_imgui_path "${engine_path}/ImGui")
set(engine_renderer_path "${engine_path}/Renderer")

add_library(Engine STATIC
    ${engine_core_path}/Application.cpp
    ${engine_core_path}/Layer.cpp
    ${engine_core_path}/LayerStack.cpp
    ${engine_core_path}/Window.cpp

    ${engine_imgui_path}/ImGuiLayer.cpp
    ${engine_renderer_path}/VulkanRenderer.cpp
)


target_compile_definitions(Engine PRIVATE
    $<$<CONFIG:Debug>:DL_DEBUG>
    $<$<CONFIG:Release>:DL_RELEASE>
    $<$<CONFIG:Dist>:DL_DEBUG>
)

target_include_directories(Engine PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
)


target_link_libraries(Engine PUBLIC
    glfw
    ImGui
    Vulkan::Vulkan
)
