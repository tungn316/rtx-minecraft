#ifndef RTXMC_GAME_HPP
#define RTXMC_GAME_HPP

#include "input.hpp"
#include "shaderprogram.hpp"
#include "gui/playerinfo.hpp"
#include "scene/camera.hpp"
#include "scene/worldaxes.hpp"

#include <glad/gl.h>

class Window;

// The game itself: owns everything in the world, updates it every frame and
// draws it.
//
// Ported from the template's MyGL (a QOpenGLWidget). The Qt parts are gone but
// the shape is the same: initializeGL / resizeGL / tick / paintGL plus input
// event handlers. main.cpp's frame loop calls them.
//
// The template's Terrain, Chunk, Player and Cube were deliberately not ported:
// designing and writing those is the project. Search for TODO(you) to find
// where they plug in.
class Game {
public:
    explicit Game(Window& window);
    ~Game();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
    Game(Game&&) = delete;
    Game& operator=(Game&&) = delete;

    // Once, after the OpenGL context exists: compile shaders, create GPU buffers.
    void InitializeGL();
    // When the window's framebuffer changes size (in pixels).
    void ResizeGL(int width, int height);
    // Every frame: move the world forward by dt seconds (input, physics, ...).
    void Tick(float dt);
    // Every frame, after Tick(): draw the 3D scene.
    void PaintGL();
    // Every frame, after PaintGL(): describe this frame's ImGui windows.
    void DrawGui();

    // Input events, forwarded from Window by main.cpp. (Template:
    // keyPressEvent / keyReleaseEvent / mouseMoveEvent / mousePressEvent.)
    // action is GLFW_PRESS / GLFW_RELEASE / GLFW_REPEAT, mods a GLFW_MOD_* mask.
    void KeyEvent(int key, int action, int mods);
    void MouseMoveEvent(double dx, double dy);
    void MousePressEvent(int button, int action, int mods);
    void WheelEvent(double dx, double dy);

private:
    Window& m_window;

    ShaderProgram m_prog_lambert; // Lambertian (diffuse) shading: for your chunks
    ShaderProgram m_prog_flat;    // No shading at all: for debug lines like the axes

    // A vertex array object (VAO) records how vertex buffers feed the shader
    // inputs, and core OpenGL won't draw without one bound. Like the template,
    // we bind one VAO for the whole program and ShaderProgram::Draw() describes
    // each Drawable's buffers again every time it draws.
    GLuint m_vao = 0;

    WorldAxes m_world_axes;
    Camera m_camera;      // free-flying debug camera
    InputBundle m_inputs; // this frame's controls, refreshed at the top of Tick()

    // TODO(you): the world and the player go here. In the template these were
    //     Terrain m_terrain; // every Chunk in the world
    //     Player m_player;   // physics, plus the Camera it looks through
    // How you store, generate and draw chunks is yours to design.

    float m_fly_speed = 15.F;       // debug camera speed, blocks per second
    float m_look_sensitivity = 0.1F; // degrees of rotation per pixel of mouse movement

    // Which GUI windows are open, and other View menu toggles
    bool m_show_player_info = true;
    bool m_show_controls_help = false;
    bool m_show_imgui_demo = false;
    bool m_wireframe = false;

    void ResetDebugCamera();
    void UpdateDebugCamera(float dt);
    void MoveDebugCamera(float dt);
    void TurnDebugCamera(float dt);
    void ReloadShaders();
    bool GameHasKeyboard() const;
    PlayerInfo GetPlayerInfo() const; // template: MyGL::sendPlayerDataToGUI()
};

#endif // RTXMC_GAME_HPP
