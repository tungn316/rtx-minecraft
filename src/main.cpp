#include "game.hpp"
#include "window.hpp"
#include "gui/imguilayer.hpp"

#include <algorithm>
#include <cstdlib>
#include <exception>
#include <iostream>

int main()
{
    try {
        // The window and its OpenGL context. (Template: QApplication,
        // QSurfaceFormat and MainWindow.) Declaration order matters: objects
        // are destroyed in reverse, so the game and GUI free their GPU
        // resources while the OpenGL context still exists.
        Window window(1280, 960, "RTX Minecraft");
        ImGuiLayer gui(window);
        Game game(window);

        // Send the window's input events to the game. (Template: Qt called
        // MyGL's keyPressEvent() etc. itself, and MainWindow's connect() calls
        // linked MyGL to the Player Info window.)
        window.on_framebuffer_resize = [&](int w, int h) { game.ResizeGL(w, h); };
        window.on_key = [&](int key, int, int action, int mods) { game.KeyEvent(key, action, mods); };
        window.on_mouse_button = [&](int button, int action, int mods) { game.MousePressEvent(button, action, mods); };
        window.on_mouse_move = [&](double dx, double dy) { game.MouseMoveEvent(dx, dy); };
        window.on_scroll = [&](double dx, double dy) { game.WheelEvent(dx, dy); };

        game.InitializeGL();
        const glm::ivec2 size = window.FramebufferSize();
        game.ResizeGL(size.x, size.y);

        // The frame loop: one iteration per frame, paced by vsync. (The
        // template used a QTimer that fired every 16 ms instead.)
        double previous_time = window.Time();
        while (!window.ShouldClose()) {
            window.PollEvents(); // runs the input callbacks above

            if (window.IsMinimized()) {
                window.WaitEvents(); // nothing to draw into, so sleep until something happens
                previous_time = window.Time();
                continue;
            }

            // Seconds since the previous frame. Capped, so stopping at a
            // breakpoint (or dragging the window) doesn't produce one huge step
            // that flings the player through the world.
            const double now = window.Time();
            const float dt = static_cast<float>(std::min(now - previous_time, 0.1));
            previous_time = now;

            gui.BeginFrame(); // from here until EndFrame(), any code may call ImGui::
            game.Tick(dt);
            game.PaintGL();
            game.DrawGui();
            gui.EndFrame();

            window.SwapBuffers();
        }
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
