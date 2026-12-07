#ifndef RTXMC_INPUT_HPP
#define RTXMC_INPUT_HPP

// The state of the player's controls for one frame.
//
// Game fills this in at the start of every Tick() and passes it to whatever
// reacts to input; in the template that was Player::tick(dT, input). Add a
// field here when you need a new control (e.g. a hotbar slot), then set it in
// Game::Tick().
//
// Template: struct InputBundle in scene/entity.h
struct InputBundle {
    bool w_pressed = false, a_pressed = false, s_pressed = false, d_pressed = false;
    bool q_pressed = false, e_pressed = false;
    bool space_pressed = false;
    bool shift_pressed = false;

    // How far the mouse moved since the last frame, in screen pixels. Only
    // non-zero while the cursor is captured (click in the window; Esc releases).
    float mouse_dx = 0.F;
    float mouse_dy = 0.F;
};

#endif // RTXMC_INPUT_HPP
