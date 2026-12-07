#ifndef RTXMC_GUI_PLAYERINFO_HPP
#define RTXMC_GUI_PLAYERINFO_HPP

#include "glm_includes.hpp"

// What the "Player Info" window shows. Game::GetPlayerInfo() fills it in each frame.
//
// Template: forms/playerinfo.ui + PlayerInfo, which MyGL updated through its
// sig_sendPlayerPos/Vel/Acc/Look/Chunk/TerrainZone signals.
struct PlayerInfo {
    glm::vec3 position{0.F};
    glm::vec3 velocity{0.F};
    glm::vec3 acceleration{0.F};
    glm::vec3 look{0.F, 0.F, -1.F};
    glm::ivec2 chunk{0};       // x, z of the chunk the player is standing in
    glm::ivec2 terrain_zone{0}; // x, z of the terrain-generation zone the player is in
};

// Draws the "Player Info" window. Clicking its close button sets *open to false.
void DrawPlayerInfoWindow(const PlayerInfo& info, bool* open);

#endif // RTXMC_GUI_PLAYERINFO_HPP
