message(STATUS "    Building Vendors")

# glfw
message(STATUS "    Building GLFW")
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "Build GLFW examples" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "Build GLFW tests" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "Build GLFW docs" FORCE)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(STATUS "Setting up GLFW for linux")
    set(GLFW_BUILD_WAYLAND ON CACHE BOOL "Build Wayland support" FORCE)
    set(GLFW_BUILD_X11 ON CACHE BOOL "Build X11 support" FORCE)
endif()

add_subdirectory(glfw)

# imgui
message(STATUS "    Building ImGui")
add_library(ImGui STATIC)
target_sources(ImGui PRIVATE
    imgui/imgui.cpp
    imgui/imgui_draw.cpp
    imgui/imgui_tables.cpp
    imgui/imgui_widgets.cpp
    imgui/imgui_demo.cpp
    imgui/backends/imgui_impl_glfw.cpp
    imgui/backends/imgui_impl_vulkan.cpp
)

target_include_directories(ImGui PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/imgui>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/imgui/backends>
)

set_property(TARGET ImGui PROPERTY POSITION_INDEPENDENT_CODE ON)
