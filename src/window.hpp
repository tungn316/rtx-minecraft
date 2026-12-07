#ifndef RTXMC_WINDOW_HPP
#define RTXMC_WINDOW_HPP

#include "glm_includes.hpp"
#include <functional>

struct GLFWwindow;

// The OS window and its OpenGL context.
//
// Replaces the template's MainWindow (a QMainWindow), plus the work Qt did for
// us behind QOpenGLWidget:
//   - choosing the OpenGL version/profile   (QSurfaceFormat in main.cpp)
//   - loading the OpenGL functions          (initializeOpenGLFunctions())
//   - turning OS input into events          (keyPressEvent(), mouseMoveEvent(), ...)
//
// Window knows nothing about the game. It reports events through the on...
// callbacks below; main.cpp connects them to Game, the same job the template's
// connect(SIGNAL, SLOT) calls did.
class Window {
public:
    // Opens the window and makes its OpenGL (4.1+ core) context current.
    // Throws std::runtime_error if that fails.
    Window(int width, int height, const char* title);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    Window(Window&&) = delete;
    Window& operator=(Window&&) = delete;

    [[nodiscard]] bool ShouldClose() const;
    void RequestClose(); // template: QApplication::exit()

    // Processes pending OS events; the on... callbacks fire from in here.
    static void PollEvents();
    // Like PollEvents(), but first sleeps until at least one event arrives.
    static void WaitEvents();
    // Shows the frame we just drew. Blocks until the monitor's next refresh
    // while vsync is on.
    void SwapBuffers();

    [[nodiscard]] bool IsMinimized() const;
    [[nodiscard]] glm::ivec2 FramebufferSize() const; // in pixels: use this for glViewport
    [[nodiscard]] static double Time();               // seconds since the window was created

    void SetVSync(bool enabled);
    [[nodiscard]] bool VSync() const { return m_vsync; }

    // A captured cursor is hidden and locked to the window, and mouse movement
    // is reported without limits: what first-person mouse look needs.
    // (Replaces the template's setCursor(Qt::BlankCursor) + moveMouseToCenter().)
    void SetCursorCaptured(bool captured);
    [[nodiscard]] bool CursorCaptured() const { return m_cursor_captured; }

    // Is this key / mouse button held right now? Pass GLFW_KEY_* / GLFW_MOUSE_BUTTON_*.
    [[nodiscard]] bool IsKeyDown(int key) const;
    [[nodiscard]] bool IsMouseButtonDown(int button) const;

    [[nodiscard]] GLFWwindow* Handle() const { return m_window; }

    // --- Events (see main.cpp for where these are connected) ---------------
    // action is GLFW_PRESS, GLFW_RELEASE or GLFW_REPEAT; mods is a GLFW_MOD_* bitmask.
    std::function<void(int width, int height)> on_framebuffer_resize;
    std::function<void(int key, int scancode, int action, int mods)> on_key;
    std::function<void(int button, int action, int mods)> on_mouse_button;
    std::function<void(double dx, double dy)> on_mouse_move; // movement since the last event
    std::function<void(double xoffset, double yoffset)> on_scroll;

private:
    GLFWwindow* m_window = nullptr;
    bool m_vsync = true;
    bool m_cursor_captured = false;

    bool m_has_last_cursor_pos = false;
    double m_last_cursor_x = 0.0, m_last_cursor_y = 0.0;

    // GLFW is a C library: its callbacks are plain functions. These find the
    // Window via glfwGetWindowUserPointer() and forward to the on... members.
    static void FramebufferSizeCallback(GLFWwindow* w, int width, int height);
    static void KeyCallback(GLFWwindow* w, int key, int scancode, int action, int mods);
    static void MouseButtonCallback(GLFWwindow* w, int button, int action, int mods);
    static void CursorPosCallback(GLFWwindow* w, double x, double y);
    static void ScrollCallback(GLFWwindow* w, double xoffset, double yoffset);
};

#endif // RTXMC_WINDOW_HPP
