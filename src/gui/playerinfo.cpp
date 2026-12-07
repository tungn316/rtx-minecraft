#include "gui/playerinfo.hpp"

#include <imgui.h>

namespace {

void Row(const char* label, const glm::vec3& v)
{
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(label);
    ImGui::TableNextColumn();
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg): ImGui's text API is printf-style
    ImGui::Text("(%.2f, %.2f, %.2f)", v.x, v.y, v.z);
}

void Row(const char* label, const glm::ivec2& v)
{
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(label);
    ImGui::TableNextColumn();
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg): ImGui's text API is printf-style
    ImGui::Text("(%d, %d)", v.x, v.y);
}

} // namespace

void DrawPlayerInfoWindow(const PlayerInfo& info, bool* open)
{
    // Only applies the first time; after that ImGui remembers where you left
    // the window (in imgui.ini).
    ImGui::SetNextWindowPos(ImVec2(10.F, 40.F), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("Player Info", open, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (ImGui::BeginTable("player", 2)) {
            Row("Position", info.position);
            Row("Velocity", info.velocity);
            Row("Acceleration", info.acceleration);
            Row("Look vector", info.look);
            Row("Chunk", info.chunk);
            Row("Terrain zone", info.terrain_zone);
            ImGui::EndTable();
        }
    }
    ImGui::End(); // must be called even when Begin() returns false (window collapsed)
}
