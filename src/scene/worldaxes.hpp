#ifndef RTXMC_SCENE_WORLDAXES_HPP
#define RTXMC_SCENE_WORLDAXES_HPP

#include "drawable.hpp"

// Three unit-length lines from the origin: +X red, +Y green, +Z blue.
// Draw it with the flat shader, and use u_Model to place and size it (see
// Game::PaintGL()).
//
// Template: WorldAxes, which was hard-coded to sit at (32, 129, 32). This is
// also the smallest complete Drawable in the project, a good one to copy.
class WorldAxes : public Drawable {
public:
    void CreateVBOdata() override;
    GLenum DrawMode() override;
};

#endif // RTXMC_SCENE_WORLDAXES_HPP
