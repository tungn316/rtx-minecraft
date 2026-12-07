#include "game.hpp"
#include "gldebug.hpp"
#include "window.hpp"
#include "gui/controlshelp.hpp"

#include <GLFW/glfw3.h>
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace {

// Where the debug camera starts, and returns to when you press R. The
// template spawned its player at (48, 129, 48), with eyes 1.5 blocks up.
constexpr glm::vec3 k_debug_camera_start(48.F, 130.5F, 48.F);

// Where the world axes are drawn, and how long they are. The template's sat
// here, in the middle of its 64 x 64 block test scene.
constexpr glm::vec3 k_axes_origin(32.F, 129.F, 32.F);
constexpr float k_axes_length = 8.F;

// The colour the screen is cleared to every frame: the template's sky blue.
constexpr glm::vec4 k_sky_color(0.37F, 0.74F, 1.0F, 1.F);

} // namespace

Game::Game(Window& window)
    : m_window(window), m_camera(k_debug_camera_start)
{
    ResetDebugCamera();
}

Game::~Game()
{
    glDeleteVertexArrays(1, &m_vao);
}

void Game::InitializeGL()
{
    // Print which OpenGL we got, and ask the driver to report errors.
    DebugContextVersion();
    if (!EnableGLDebugOutput()) {
        std::cout << "OpenGL debug output is unavailable; call PrintGLErrorLog() to look for errors.\n";
    }

    // Set a few settings/modes in OpenGL rendering
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    // Set the color with which the screen is filled at the start of each render call.
    glClearColor(k_sky_color.r, k_sky_color.g, k_sky_color.b, k_sky_color.a);

    // Create and bind the program's one VAO (see game.hpp). Do this before
    // creating any buffers: in core OpenGL, an index buffer binding is stored
    // inside the currently bound VAO.
    glGenVertexArrays(1, &m_vao);
    glBindVertexArray(m_vao);

    m_world_axes.CreateVBOdata();

    // Compile the shaders in glsl/. Throws if they have errors.
    m_prog_lambert.Create("lambert.vert.glsl", "lambert.frag.glsl");
    m_prog_flat.Create("flat.vert.glsl", "flat.frag.glsl");

    // TODO(you): create your world here. (Template: m_terrain.CreateTestScene().)
}

void Game::ResizeGL(int width, int height)
{
    if (width <= 0 || height <= 0) {
        return; // minimised
    }
    glViewport(0, 0, width, height);
    m_camera.SetWidthHeight(static_cast<unsigned>(width), static_cast<unsigned>(height));
    // TODO(you): once the player has the camera, update that one instead.
}

// Called once per frame by main.cpp. The template called MyGL::tick() from a
// 16 ms QTimer instead, and computed dT itself.
void Game::Tick(float dt)
{
    // 1. Read this frame's controls into m_inputs. Keys are polled ("is W held
    //    right now?") rather than tracked through press/release events, so a key
    //    can't get stuck down if it was released while an ImGui window had focus.
    const bool keys = GameHasKeyboard();
    auto held = [&](int key) { return keys && m_window.IsKeyDown(key); };
    m_inputs.w_pressed = held(GLFW_KEY_W);
    m_inputs.a_pressed = held(GLFW_KEY_A);
    m_inputs.s_pressed = held(GLFW_KEY_S);
    m_inputs.d_pressed = held(GLFW_KEY_D);
    m_inputs.q_pressed = held(GLFW_KEY_Q);
    m_inputs.e_pressed = held(GLFW_KEY_E);
    m_inputs.space_pressed = held(GLFW_KEY_SPACE);
    m_inputs.shift_pressed = held(GLFW_KEY_LEFT_SHIFT) || held(GLFW_KEY_RIGHT_SHIFT);
    // (mouse_dx / mouse_dy were added up by MouseMoveEvent() since the last tick.)

    // 2. Update the world.
    // TODO(you): replace the debug camera with your player, e.g.
    //     m_player.Tick(dt, m_inputs);
    // and create / load the chunks around the player here.
    UpdateDebugCamera(dt);

    // 3. This frame's mouse movement has been used up.
    m_inputs.mouse_dx = 0.F;
    m_inputs.mouse_dy = 0.F;
}

// A free-flying camera, so you can look around before the player and its
// physics exist. (In the template, these bindings moved the Player directly.)
void Game::UpdateDebugCamera(float dt)
{
    MoveDebugCamera(dt);
    TurnDebugCamera(dt);
}

void Game::MoveDebugCamera(float dt)
{
    const float distance = m_fly_speed * (m_inputs.shift_pressed ? 5.F : 1.F) * dt;
    if (m_inputs.w_pressed) {
        m_camera.MoveForwardLocal(distance);
    }
    if (m_inputs.s_pressed) {
        m_camera.MoveForwardLocal(-distance);
    }
    if (m_inputs.d_pressed) {
        m_camera.MoveRightLocal(distance);
    }
    if (m_inputs.a_pressed) {
        m_camera.MoveRightLocal(-distance);
    }
    if (m_inputs.e_pressed) {
        m_camera.MoveUpGlobal(distance);
    }
    if (m_inputs.q_pressed) {
        m_camera.MoveUpGlobal(-distance);
    }
}

void Game::TurnDebugCamera(float dt)
{
    // Turning, in degrees: from the mouse (only moves while captured) and the
    // arrow keys. Screen y grows downwards, hence the minus signs.
    float yaw = -m_inputs.mouse_dx * m_look_sensitivity; // positive turns left
    float pitch = -m_inputs.mouse_dy * m_look_sensitivity; // positive looks up
    if (GameHasKeyboard()) {
        const float turn = 90.F * dt; // degrees per second
        if (m_window.IsKeyDown(GLFW_KEY_LEFT)) {
            yaw += turn;
        }
        if (m_window.IsKeyDown(GLFW_KEY_RIGHT)) {
            yaw -= turn;
        }
        if (m_window.IsKeyDown(GLFW_KEY_UP)) {
            pitch += turn;
        }
        if (m_window.IsKeyDown(GLFW_KEY_DOWN)) {
            pitch -= turn;
        }
    }

    // Turn around the world's up axis, so the horizon stays level...
    if (yaw != 0.F) {
        m_camera.RotateOnUpGlobal(yaw);
    }
    // ...and look up/down around the camera's own right axis, stopping just
    // short of straight up/down, where the view would flip over.
    if (pitch != 0.F) {
        const float current = glm::degrees(std::asin(glm::clamp(m_camera.Forward().y, -1.F, 1.F)));
        const float target = glm::clamp(current + pitch, -89.F, 89.F);
        m_camera.RotateOnRightLocal(target - current);
    }
}

void Game::ResetDebugCamera()
{
    m_camera = Camera(m_camera.Width(), m_camera.Height(), k_debug_camera_start);
    m_camera.RotateOnUpGlobal(45.F); // face the world axes
}

// Called once per frame by main.cpp, after Tick().
void Game::PaintGL()
{
    // Clear the screen so that we only see newly drawn images
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glBindVertexArray(m_vao);
    glPolygonMode(GL_FRONT_AND_BACK, m_wireframe ? GL_LINE : GL_FILL);

    // Give every shader this frame's camera. Uniforms are set every frame, not
    // once, because a reloaded (F5) shader program starts with them all at 0.
    const glm::mat4 view_proj = m_camera.GetViewProj();
    m_prog_lambert.SetUnifMat4("u_ViewProj", view_proj);
    m_prog_flat.SetUnifMat4("u_ViewProj", view_proj);
    // Identity model matrix = "vertex positions are already in world space",
    // which is how the template's chunks stored them.
    m_prog_lambert.SetUnifMat4("u_Model", glm::mat4(1.F));
    m_prog_lambert.SetUnifMat4("u_ModelInvTr", glm::mat4(1.F));

    // TODO(you): draw your world here, e.g. every chunk near the player:
    //     m_prog_lambert.Draw(*chunk);
    // (Template: renderTerrain() -> m_terrain.draw(...).)

    // Draw the axes with depth testing off, so they show through everything.
    glDisable(GL_DEPTH_TEST);
    m_prog_flat.SetUnifMat4("u_Model", glm::translate(glm::mat4(1.F), k_axes_origin) *
                                          glm::scale(glm::mat4(1.F), glm::vec3(k_axes_length)));
    m_prog_flat.Draw(m_world_axes);
    glEnable(GL_DEPTH_TEST);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

void Game::DrawGui()
{
    // The menu bar along the top. (Template: forms/mainwindow.ui)
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Reload shaders", "F5")) {
                ReloadShaders();
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Quit", "Ctrl+Q")) {
                m_window.RequestClose();
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Player info", "F3", &m_show_player_info);
            ImGui::MenuItem("Wireframe", nullptr, &m_wireframe);
            bool vsync = m_window.VSync();
            if (ImGui::MenuItem("VSync", nullptr, &vsync)) {
                m_window.SetVSync(vsync);
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Help")) {
            ImGui::MenuItem("Controls", nullptr, &m_show_controls_help);
            ImGui::MenuItem("Dear ImGui demo", nullptr, &m_show_imgui_demo);
            ImGui::EndMenu();
        }

        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg): ImGui's text API is printf-style
        ImGui::TextDisabled(m_window.CursorCaptured() ? "  Esc releases the mouse"
                                                      : "  Click the view to look around");

        // Frame time and FPS (ImGui averages them over the last 60 frames), right-aligned.
        const ImGuiIO& io = ImGui::GetIO();
        std::ostringstream text;
        text << std::fixed << std::setprecision(2) << 1000.F / io.Framerate << " ms  "
             << std::setprecision(0) << io.Framerate << " FPS";
        const std::string perf = text.str();
        const float width = ImGui::CalcTextSize(perf.c_str()).x + ImGui::GetStyle().ItemSpacing.x;
        ImGui::SameLine(ImGui::GetWindowWidth() - width);
        ImGui::TextUnformatted(perf.c_str());

        ImGui::EndMainMenuBar();
    }

    if (m_show_player_info) {
        DrawPlayerInfoWindow(GetPlayerInfo(), &m_show_player_info);
    }
    if (m_show_controls_help) {
        DrawControlsHelpWindow(&m_show_controls_help);
    }
    if (m_show_imgui_demo) {
        ImGui::ShowDemoWindow(&m_show_imgui_demo);
    }
}

// What the Player Info window shows. (Template: MyGL::sendPlayerDataToGUI().)
PlayerInfo Game::GetPlayerInfo() const
{
    PlayerInfo info;
    // TODO(you): report your Player here instead of the debug camera, including
    // its velocity and acceleration.
    info.position = m_camera.Position();
    info.look = m_camera.Forward();

    // The chunk and terrain-generation zone containing that position. 16 and 64
    // are the template's chunk and zone widths; swap in your own constants.
    // floor() matters for negative coordinates: x = -1 is in the chunk starting
    // at x = -16, but integer division (-1 / 16) would say 0.
    const glm::vec2 xz(info.position.x, info.position.z);
    info.chunk = 16 * glm::ivec2(glm::floor(xz / 16.F));
    info.terrain_zone = 64 * glm::ivec2(glm::floor(xz / 64.F));
    return info;
}

void Game::ReloadShaders()
{
    bool ok = m_prog_lambert.Reload();
    ok = m_prog_flat.Reload() && ok;
    std::cout << (ok ? "Shaders reloaded.\n" : "Some shaders failed to reload (errors above).\n");
}

// False while you're typing into an ImGui widget: keys belong to it then.
bool Game::GameHasKeyboard() const
{
    return m_window.CursorCaptured() || !ImGui::GetIO().WantCaptureKeyboard;
}

void Game::KeyEvent(int key, int action, int mods)
{
    if (action == GLFW_RELEASE || !GameHasKeyboard()) {
        return;
    }
    // Held keys (movement) are read in Tick(). This is for one-off actions.
    // GLFW_REPEAT events arrive while a key is held down: only the FOV keys
    // use them, so holding 1 or 2 zooms smoothly.
    const bool repeat = action == GLFW_REPEAT;
    const bool ctrl = (static_cast<unsigned>(mods) & static_cast<unsigned>(GLFW_MOD_CONTROL)) != 0;
    switch (key) {
    case GLFW_KEY_ESCAPE:
        m_window.SetCursorCaptured(false);
        break;
    case GLFW_KEY_Q:
        if (ctrl && !repeat) {
            m_window.RequestClose();
        }
        break;
    case GLFW_KEY_F3:
        if (!repeat) {
            m_show_player_info = !m_show_player_info;
        }
        break;
    case GLFW_KEY_F5:
        if (!repeat) {
            ReloadShaders();
        }
        break;
    case GLFW_KEY_R:
        if (!repeat) {
            ResetDebugCamera();
        }
        break;
    case GLFW_KEY_1:
        m_camera.SetFovy(std::min(m_camera.Fovy() + 2.F, 120.F));
        break;
    case GLFW_KEY_2:
        m_camera.SetFovy(std::max(m_camera.Fovy() - 2.F, 10.F));
        break;
    default:
        // TODO(you): other one-off actions (toggle flying, inventory, ...).
        break;
    }
}

void Game::MouseMoveEvent(double dx, double dy)
{
    // The mouse only steers the game while it's captured; otherwise it
    // belongs to the GUI.
    if (m_window.CursorCaptured()) {
        m_inputs.mouse_dx += static_cast<float>(dx);
        m_inputs.mouse_dy += static_cast<float>(dy);
    }
}

void Game::MousePressEvent(int button, int action, [[maybe_unused]] int mods)
{
    if (action != GLFW_PRESS) {
        return;
    }
    if (!m_window.CursorCaptured()) {
        // A left click on the 3D view (not on an ImGui window) captures the mouse.
        if (button == GLFW_MOUSE_BUTTON_LEFT && !ImGui::GetIO().WantCaptureMouse) {
            m_window.SetCursorCaptured(true);
        }
        return;
    }
    // TODO(you): clicks while playing, e.g. break (left) and place (right) blocks.
}

void Game::WheelEvent([[maybe_unused]] double dx, [[maybe_unused]] double dy)
{
    // TODO(you): e.g. scroll through the hotbar.
}
