#include "gui/controlshelp.hpp"

#include <imgui.h>

#include <array>
#include <utility>

void DrawControlsHelpWindow(bool* open)
{
    // When you add or change a binding in Game::KeyEvent() / Game::Tick(),
    // update this list too.
    static constexpr auto k_controls = std::to_array<std::pair<const char*, const char*>>({
        {"Left click", "Capture the mouse (look around)"},
        {"Esc", "Release the mouse"},
        {"Mouse", "Look around (while captured)"},
        {"Arrow keys", "Look around"},
        {"W / A / S / D", "Move forward / left / back / right"},
        {"E / Q", "Move up / down"},
        {"Shift", "Move faster"},
        {"1 / 2", "Increase / decrease field of view"},
        {"R", "Reset the camera"},
        {"F3", "Show / hide Player Info"},
        {"F5", "Reload shaders from glsl/"},
        {"Ctrl+Q", "Quit"},
    });

    ImGui::SetNextWindowPos(ImVec2(10.F, 260.F), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("Controls", open, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (ImGui::BeginTable("controls", 2, ImGuiTableFlags_RowBg)) {
            for (const auto& [keys, action] : k_controls) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(keys);
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(action);
            }
            ImGui::EndTable();
        }
    }
    ImGui::End();
}
