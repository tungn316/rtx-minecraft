#include "gui/imguilayer.hpp"
#include "window.hpp"

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

ImGuiLayer::ImGuiLayer(Window& window)
    : m_window(window)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();

    // Make the GUI bigger on high-DPI screens. (This is 1 on Wayland and macOS,
    // where the OS already scales window coordinates for us.)
    const float scale = ImGui_ImplGlfw_GetContentScaleForMonitor(glfwGetPrimaryMonitor());
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(scale);
    style.FontScaleDpi = scale;

    // Use ImGui's built-in scalable font.
    ImGui::GetIO().Fonts->AddFontDefaultVector();

    // `true`: ImGui installs its own GLFW input callbacks, and passes every
    // event on to the ones Window installed before it.
    ImGui_ImplGlfw_InitForOpenGL(window.Handle(), true);
    ImGui_ImplOpenGL3_Init("#version 410 core");
}

ImGuiLayer::~ImGuiLayer()
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void ImGuiLayer::BeginFrame()
{
    // While the game has captured the cursor (mouse look), the cursor is hidden
    // and ImGui must ignore it, or invisible clicks would land on its windows.
    ImGuiIO& io = ImGui::GetIO();
    auto flags = static_cast<unsigned int>(io.ConfigFlags);
    constexpr auto k_no_mouse = static_cast<unsigned int>(ImGuiConfigFlags_NoMouse);
    if (m_window.CursorCaptured()) {
        flags |= k_no_mouse;
    } else {
        flags &= ~k_no_mouse;
    }
    io.ConfigFlags = static_cast<ImGuiConfigFlags>(flags);

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void ImGuiLayer::EndFrame()
{
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
