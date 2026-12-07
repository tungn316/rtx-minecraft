#include "window.hpp"

#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <iostream>
#include <stdexcept>

namespace {

void GlfwErrorCallback(int code, const char* description)
{
    std::cerr << "GLFW error " << code << ": " << description << '\n';
}

Window& WindowFrom(GLFWwindow* w)
{
    return *static_cast<Window*>(glfwGetWindowUserPointer(w));
}

} // namespace

Window::Window(int width, int height, const char* title)
{
    glfwSetErrorCallback(GlfwErrorCallback);
    // Wayland: let the compositor draw the window decorations (title bar,
    // borders) rather than loading libdecor, which pulls GTK and its threads
    // into our process. On compositors that don't offer that (GNOME), GLFW
    // draws a simple frame itself.
    glfwInitHint(GLFW_WAYLAND_LIBDECOR, GLFW_WAYLAND_DISABLE_LIBDECOR);
    if (glfwInit() == GLFW_FALSE) {
        throw std::runtime_error("Failed to initialise GLFW");
    }

    // Ask for an OpenGL 4.1 core-profile context. (The template asked Qt for 4.0
    // core.) This is a minimum: drivers hand back the newest version they
    // support, i.e. 4.6 with Mesa / NVIDIA / AMD. 4.1 is what macOS stops at.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE); // required on macOS, harmless elsewhere
#ifndef NDEBUG
    // Debug builds: ask the driver for detailed error messages (see gldebug.hpp).
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);
#endif
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    // glfwWindowHint(GLFW_SAMPLES, 4); // Uncomment for nice antialiasing. Not always supported.
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE); // bigger window on high-DPI screens (Windows/X11)

    m_window = glfwCreateWindow(width, height, title, nullptr, nullptr);
    if (m_window == nullptr) {
        glfwTerminate();
        throw std::runtime_error(
            "Failed to create a window with an OpenGL 4.1 core context. "
            "Update your graphics drivers; on a laptop with two GPUs, make sure the dedicated one is used.");
    }
    glfwMakeContextCurrent(m_window);

    // Look up the address of every OpenGL function. Before this, calling any
    // gl* function would crash.
    if (gladLoadGL(glfwGetProcAddress) == 0) {
        glfwDestroyWindow(m_window);
        glfwTerminate();
        throw std::runtime_error("Failed to load OpenGL functions (glad)");
    }

    SetVSync(true);

    glfwSetWindowUserPointer(m_window, this);
    glfwSetFramebufferSizeCallback(m_window, FramebufferSizeCallback);
    glfwSetKeyCallback(m_window, KeyCallback);
    glfwSetMouseButtonCallback(m_window, MouseButtonCallback);
    glfwSetCursorPosCallback(m_window, CursorPosCallback);
    glfwSetScrollCallback(m_window, ScrollCallback);
}

Window::~Window()
{
    glfwDestroyWindow(m_window);
    glfwTerminate();
}

bool Window::ShouldClose() const { return glfwWindowShouldClose(m_window) != GLFW_FALSE; }
void Window::RequestClose() { glfwSetWindowShouldClose(m_window, GLFW_TRUE); }
void Window::PollEvents() { glfwPollEvents(); }
void Window::WaitEvents() { glfwWaitEvents(); }
void Window::SwapBuffers() { glfwSwapBuffers(m_window); }
double Window::Time() { return glfwGetTime(); }

bool Window::IsMinimized() const
{
    const glm::ivec2 size = FramebufferSize();
    return glfwGetWindowAttrib(m_window, GLFW_ICONIFIED) != GLFW_FALSE || size.x == 0 || size.y == 0;
}

glm::ivec2 Window::FramebufferSize() const
{
    glm::ivec2 size(0);
    glfwGetFramebufferSize(m_window, &size.x, &size.y);
    return size;
}

void Window::SetVSync(bool enabled)
{
    m_vsync = enabled;
    glfwSwapInterval(enabled ? 1 : 0);
}

void Window::SetCursorCaptured(bool captured)
{
    if (captured == m_cursor_captured) {
        return;
    }
    m_cursor_captured = captured;
    glfwSetInputMode(m_window, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    // Raw motion skips the OS's pointer acceleration: better for mouse look.
    if (glfwRawMouseMotionSupported() != GLFW_FALSE) {
        glfwSetInputMode(m_window, GLFW_RAW_MOUSE_MOTION, captured ? GLFW_TRUE : GLFW_FALSE);
    }
    // The cursor position jumps when the mode changes; don't report that jump
    // as mouse movement.
    m_has_last_cursor_pos = false;
}

bool Window::IsKeyDown(int key) const
{
    return glfwGetKey(m_window, key) == GLFW_PRESS;
}

bool Window::IsMouseButtonDown(int button) const
{
    return glfwGetMouseButton(m_window, button) == GLFW_PRESS;
}

// --- GLFW callbacks ----------------------------------------------------------

void Window::FramebufferSizeCallback(GLFWwindow* w, int width, int height)
{
    const Window& self = WindowFrom(w);
    if (self.on_framebuffer_resize) {
        self.on_framebuffer_resize(width, height);
    }
}

void Window::KeyCallback(GLFWwindow* w, int key, int scancode, int action, int mods)
{
    const Window& self = WindowFrom(w);
    if (self.on_key) {
        self.on_key(key, scancode, action, mods);
    }
}

void Window::MouseButtonCallback(GLFWwindow* w, int button, int action, int mods)
{
    const Window& self = WindowFrom(w);
    if (self.on_mouse_button) {
        self.on_mouse_button(button, action, mods);
    }
}

void Window::CursorPosCallback(GLFWwindow* w, double x, double y)
{
    // GLFW reports where the cursor *is*; game code wants how far it *moved*.
    Window& self = WindowFrom(w);
    if (!self.m_has_last_cursor_pos) {
        self.m_last_cursor_x = x;
        self.m_last_cursor_y = y;
        self.m_has_last_cursor_pos = true;
        return;
    }
    const double dx = x - self.m_last_cursor_x;
    const double dy = y - self.m_last_cursor_y;
    self.m_last_cursor_x = x;
    self.m_last_cursor_y = y;
    if (self.on_mouse_move) {
        self.on_mouse_move(dx, dy);
    }
}

void Window::ScrollCallback(GLFWwindow* w, double xoffset, double yoffset)
{
    const Window& self = WindowFrom(w);
    if (self.on_scroll) {
        self.on_scroll(xoffset, yoffset);
    }
}
