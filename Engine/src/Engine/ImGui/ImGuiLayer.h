#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <cstdint>
#include "Engine/Core/Layer.h"

namespace Deli
{

class ImGuiLayer: public Layer
{
public:
    ImGuiLayer();
    ~ImGuiLayer() = default;

    virtual void OnAttach() override;
    virtual void OnDetach() override;
    virtual void OnEvent() override;
    virtual void OnImGuiRender() override;

    void Begin();
    void End();

    void BlockEvents(bool block)
    {
        m_BlockEvents = block;
    }

    void SetDarkThemeColors();

    uint32_t GetActiveWidgetID() const;

private:
    bool m_BlockEvents = true;
    GLFWwindow* m_WindowHandle;
};

}  // namespace Deli
