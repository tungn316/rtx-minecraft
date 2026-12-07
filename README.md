# RTX Minecraft

A voxel game and renderer in C++20 and GLSL, built on GLFW, OpenGL 4.x, Dear ImGui and CMake.

## Building

You need:

- CMake 3.22 or newer, and a C++20 compiler (GCC 11+, Clang 16+ or Visual Studio 2022).
- [Ninja](https://ninja-build.org/) to use the presets below. Visual Studio ships with it.
- A GPU driver with OpenGL 4.1 or newer. Compute shaders and shader storage buffers need 4.3.
- An internet connection the first time you configure. CMake downloads pinned versions of GLFW, GLM and Dear ImGui into `build/<preset>/_deps`.
- **Linux only:** development headers for Wayland and/or X11, because GLFW is compiled from source. CMake builds whichever of the two it finds.
  - Fedora: `sudo dnf install wayland-devel libxkbcommon-devel libXcursor-devel libXi-devel libXinerama-devel libXrandr-devel`
  - Ubuntu/Debian: `sudo apt install libwayland-dev libxkbcommon-dev xorg-dev`

Then:

```sh
cmake --preset debug            # configure
cmake --build --preset debug    # compile
./build/debug/rtx-minecraft     # run
```

| Preset    | Use it for |
|-----------|------------|
| `debug`   | Day-to-day work. No optimisation, full debug info, OpenGL debug context. |
| `release` | Judging performance. |
| `asan`    | Debug build with AddressSanitizer + UBSan: reports memory errors and undefined behaviour as they happen. |

Without Ninja: `cmake -B build && cmake --build build`.

VS Code (CMake Tools extension), CLion and Visual Studio all read `CMakePresets.json`. For clangd, `compile_commands.json` is written to `build/<preset>/`.

## Controls

| Input | Action |
|-------|--------|
| Left click (in the 3D view) | Capture the mouse for mouse look |
| Esc | Release the mouse |
| Mouse / arrow keys | Look around |
| W A S D | Move forward / left / back / right |
| E / Q | Move up / down |
| Shift | Move faster |
| 1 / 2 | Increase / decrease field of view |
| R | Reset the camera |
| F3 | Show / hide Player Info |
| F5 | Reload shaders from `glsl/` |
| Ctrl+Q | Quit |

These drive a free-flying debug camera until you write your own player. The same list is under **Help > Controls** in the game.

## Layout

```
CMakeLists.txt           build: dependencies, warnings, sanitizer option
CMakePresets.json        the debug / release / asan presets
glsl/                    shaders, read from disk at runtime (F5 reloads them)
external/glad/           generated OpenGL 4.6 function loader (checked in)
src/
  main.cpp               creates the window, GUI and game, then runs the frame loop
  window.hpp/.cpp        GLFW window + OpenGL context; turns OS input into callbacks
  game.hpp/.cpp          the game: InitializeGL / ResizeGL / Tick / PaintGL / DrawGui + input handlers
  input.hpp              InputBundle: the controls for one frame
  shaderprogram.hpp/.cpp compile/link shaders, set uniforms, draw Drawables
  drawable.hpp/.cpp      base class for anything with GPU vertex buffers
  gldebug.hpp/.cpp       OpenGL version info and error reporting
  glm_includes.hpp       one include for GLM
  smartpointerhelp.hpp   uPtr / MkU shorthands for std::unique_ptr / std::make_unique
  gui/                   Dear ImGui setup, plus the Player Info and Controls windows
  scene/                 things in the world: Entity, Camera, WorldAxes, and your code
```

Any `.cpp` or `.hpp` you add under `src/` (say `src/scene/chunk.cpp`) is compiled automatically. There's no list to update in `CMakeLists.txt`.

## Adding to game

| Where | What goes there |
|-------|-----------------|
| `game.hpp` members | your world (the template had `Terrain m_terrain`) and player (`Player m_player`) |
| `Game::InitializeGL()` | creating the starting world |
| `Game::Tick(dt)` | `m_player.Tick(dt, m_inputs)` in place of the debug camera, and loading chunks near the player |
| `Game::PaintGL()` | drawing chunks, e.g. `m_prog_lambert.Draw(*chunk)` |
| `Game::GetPlayerInfo()` | what the Player Info window shows |
| `KeyEvent` / `MousePressEvent` / `WheelEvent` | one-off actions: break/place blocks, hotbar, ... |

Anything you draw with `ShaderProgram::Draw()` derives from `Drawable`. `scene/worldaxes.cpp` is the smallest complete example. Following the template, each vertex attribute is a `vec4` in its own buffer: `vs_Pos`, `vs_Nor`, `vs_Col`. To pack them into one interleaved buffer, extend `ShaderProgram::Draw()`; there's a TODO for it.

## Good to know

- **`glm::mat4()` is the identity matrix.** In GLM 1.x it would be all zeros, and template-style code like `SetUnifMat4("u_Model", glm::mat4())` would silently draw nothing. `GLM_FORCE_CTOR_INIT` in `CMakeLists.txt` restores the old behaviour. Writing `glm::mat4(1.f)` is still clearer.
- **Shaders are hot-reloadable.** Edit a file in `glsl/` and press F5 while the game runs. If it doesn't compile, the error is printed (file and line) and the previous version keeps running. A reloaded program starts with every uniform at 0, so set uniforms every frame, as `PaintGL()` does.
- **OpenGL errors are reported as they happen.** Debug builds create a debug context, and the driver's messages are printed by the callback in `gldebug.cpp`. Put a breakpoint there and the call stack shows the gl* call that caused it. Where that's unavailable (macOS), call `PrintGLErrorLog()` after suspect calls.
- **OpenGL version.** The game asks for 4.1 core, the most macOS supports. Mesa, NVIDIA and AMD return their newest version (4.6) anyway, and the version is printed at startup.
- **Wayland.** GLFW is told not to load libdecor, which would bring GTK into the process. Hyprland, KDE and Sway draw the window frame themselves; on GNOME, GLFW draws a simple one.
- **Regenerating glad**, for example to add an OpenGL extension: `pip install glad2==2.0.8`, then `glad --reproducible --api gl:core=4.6 --extensions GL_KHR_debug,<more> --out-path external/glad c`.
- **Updating a dependency:** change its `URL` in `CMakeLists.txt`, and replace `URL_HASH` with the `sha256sum` of the new archive.

## Credits

- Window and tooling layer adapted from the CIS 4600 Mini Minecraft base code (Spring 2026).
- [GLFW](https://www.glfw.org/) (zlib licence), [GLM](https://github.com/g-truc/glm) (MIT), [Dear ImGui](https://github.com/ocornut/imgui) (MIT), and an OpenGL loader generated by [glad](https://github.com/Dav1dde/glad) (generated code: public domain / CC0, with Apache-2.0 for the parts from the Khronos specification).
