#ifndef RTXMC_GUI_IMGUILAYER_HPP
#define RTXMC_GUI_IMGUILAYER_HPP

class Window;

// Sets up Dear ImGui for our window, and renders it each frame.
//
// Dear ImGui is an "immediate mode" GUI. There are no widget objects to create
// and keep around (unlike the template's Qt .ui forms). Instead, every frame,
// between BeginFrame() and EndFrame(), you call functions like ImGui::Text()
// or ImGui::Checkbox(); they draw that frame's GUI and return what the user
// did. See Game::DrawGui(). In the running game, Help > Dear ImGui demo shows
// every widget there is (its code is imgui_demo.cpp, under build/*/_deps).
class ImGuiLayer {
public:
    explicit ImGuiLayer(Window& window);
    ~ImGuiLayer();

    ImGuiLayer(const ImGuiLayer&) = delete;
    ImGuiLayer& operator=(const ImGuiLayer&) = delete;
    ImGuiLayer(ImGuiLayer&&) = delete;
    ImGuiLayer& operator=(ImGuiLayer&&) = delete;

    // Start a new GUI frame. ImGui:: functions can be called until EndFrame().
    void BeginFrame();
    // Draw the GUI on top of whatever was rendered this frame.
    static void EndFrame();

private:
    Window& m_window;
};

#endif // RTXMC_GUI_IMGUILAYER_HPP
