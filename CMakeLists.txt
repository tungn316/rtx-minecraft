cmake_minimum_required(VERSION 3.22...4.3)

project(RTXMinecraft
    VERSION 0.1.0
    DESCRIPTION "Voxel game / renderer written in C++ and GLSL"
    LANGUAGES C CXX)

# ---------------------------------------------------------------------------
# Options (the equivalent of the CONFIG switches in the old miniMinecraft.pro)
# ---------------------------------------------------------------------------
option(RTXMC_ENABLE_ASAN "Build with AddressSanitizer + UndefinedBehaviorSanitizer" OFF)
option(RTXMC_WARNINGS_AS_ERRORS "Treat compiler warnings in our own code as errors" OFF)

# Default to a Debug build when no build type was given (single-config generators only).
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# Writes build/<preset>/compile_commands.json for clangd / IDE code completion.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---------------------------------------------------------------------------
# Third-party libraries
#
# These are downloaded once (into build/<preset>/_deps) at pinned versions, so
# every machine builds against exactly the same code. To upgrade one, change its
# URL and update the SHA256 (`sha256sum` the downloaded archive).
# ---------------------------------------------------------------------------
include(FetchContent)

# --- GLFW: window, OpenGL context, keyboard and mouse input ----------------
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)

# On Linux GLFW can talk to X11 and/or Wayland, and building either backend
# needs that system's development headers. Build whichever backends this
# machine has headers for, instead of failing on the missing one.
# (Install both sets of packages listed in README.md to get both.)
if(UNIX AND NOT APPLE)
    find_package(X11 QUIET)
    if(X11_FOUND AND X11_Xrandr_INCLUDE_PATH AND X11_Xinerama_INCLUDE_PATH AND X11_Xkb_INCLUDE_PATH
       AND X11_Xcursor_INCLUDE_PATH AND X11_Xi_INCLUDE_PATH AND X11_Xshape_INCLUDE_PATH)
        set(GLFW_BUILD_X11 ON)
    else()
        set(GLFW_BUILD_X11 OFF)
    endif()

    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(RTXMC_WAYLAND QUIET wayland-client wayland-cursor wayland-egl xkbcommon)
    endif()
    find_program(RTXMC_WAYLAND_SCANNER NAMES wayland-scanner)
    if(RTXMC_WAYLAND_FOUND AND RTXMC_WAYLAND_SCANNER)
        set(GLFW_BUILD_WAYLAND ON)
    else()
        set(GLFW_BUILD_WAYLAND OFF)
    endif()

    message(STATUS "GLFW backends: X11=${GLFW_BUILD_X11} Wayland=${GLFW_BUILD_WAYLAND}")
    if(NOT GLFW_BUILD_X11 AND NOT GLFW_BUILD_WAYLAND)
        message(FATAL_ERROR
            "GLFW needs the development packages for X11 or Wayland (or both).\n"
            "  Fedora: sudo dnf install wayland-devel libxkbcommon-devel libXcursor-devel libXi-devel libXinerama-devel libXrandr-devel\n"
            "  Ubuntu: sudo apt install libwayland-dev libxkbcommon-dev xorg-dev")
    endif()
endif()

FetchContent_Declare(glfw
    URL      https://github.com/glfw/glfw/archive/refs/tags/3.5.1.tar.gz
    URL_HASH SHA256=5234f4f29473e9a06bc7847d8371858dd135d38466eeeaa652fdc9f8f9ff0c20
    DOWNLOAD_NO_PROGRESS TRUE)

# --- GLM: vector / matrix maths matching GLSL's types ------------------------
set(GLM_BUILD_LIBRARY OFF CACHE BOOL "" FORCE) # header-only
set(GLM_BUILD_TESTS   OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glm
    URL      https://github.com/g-truc/glm/archive/refs/tags/1.0.3.tar.gz
    URL_HASH SHA256=6775e47231a446fd086d660ecc18bcd076531cfedd912fbd66e576b118607001
    DOWNLOAD_NO_PROGRESS TRUE)

# --- Dear ImGui: debug GUI (replaces the Qt .ui forms) -----------------------
FetchContent_Declare(imgui
    URL      https://github.com/ocornut/imgui/archive/refs/tags/v1.93.1.tar.gz
    URL_HASH SHA256=ab054563b427b32d3096a1bd975813d355aaabecfeb537f13cfda9d1dedfe2af
    DOWNLOAD_NO_PROGRESS TRUE)

FetchContent_MakeAvailable(glfw glm imgui)

# Dear ImGui ships without a CMake build, so compile it (core + the GLFW and
# OpenGL 3 backends) into a small static library here.
add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(imgui SYSTEM PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC glfw PRIVATE ${CMAKE_DL_LIBS})
# Stops <GLFW/glfw3.h> from including the system's <GL/gl.h>; glad provides GL.
target_compile_definitions(imgui PUBLIC GLFW_INCLUDE_NONE)

# --- glad: loads the OpenGL 4.6 core functions at runtime --------------------
# Generated code, checked in under external/glad (see README.md to regenerate).
add_library(glad STATIC external/glad/src/gl.c)
target_include_directories(glad SYSTEM PUBLIC external/glad/include)

# ---------------------------------------------------------------------------
# The game
#
# Every .cpp/.hpp under src/ is part of the build. Adding a file (say
# src/scene/chunk.cpp) needs no edit here: CONFIGURE_DEPENDS makes the next
# build notice it and re-run CMake automatically.
# ---------------------------------------------------------------------------
file(GLOB_RECURSE RTXMC_SOURCES CONFIGURE_DEPENDS
    ${PROJECT_SOURCE_DIR}/src/*.cpp
    ${PROJECT_SOURCE_DIR}/src/*.hpp)

add_executable(rtx-minecraft ${RTXMC_SOURCES})
target_compile_features(rtx-minecraft PRIVATE cxx_std_20)
set_target_properties(rtx-minecraft PROPERTIES
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES OFF) # we don't use C++20 modules; skip scanning for them
target_include_directories(rtx-minecraft PRIVATE src)
target_link_libraries(rtx-minecraft PRIVATE glad glfw glm::glm imgui)

target_compile_definitions(rtx-minecraft PRIVATE
    # Shaders are loaded from the source tree at runtime, not baked into the
    # executable (the old glsl.qrc did that). Edit a .glsl file while the game
    # is running and press F5 to see the change.
    RTXMC_SHADER_DIR="${PROJECT_SOURCE_DIR}/glsl"
    GLFW_INCLUDE_NONE
    # GLM 1.x leaves glm::mat4() / glm::vec3() as all zeros. The template (and
    # most older GLM code) expects glm::mat4() to be the identity matrix; this
    # brings that behaviour back.
    GLM_FORCE_CTOR_INIT
    # Allows the glm/gtx/* headers (glm::to_string, etc.).
    GLM_ENABLE_EXPERIMENTAL)

# Warnings: only for our code, not the third-party libraries.
if(MSVC)
    target_compile_options(rtx-minecraft PRIVATE /W4 /permissive- /utf-8)
    if(RTXMC_WARNINGS_AS_ERRORS)
        target_compile_options(rtx-minecraft PRIVATE /WX)
    endif()
else()
    target_compile_options(rtx-minecraft PRIVATE
        -Wall -Wextra -Wpedantic -Winit-self
        -fno-omit-frame-pointer
        $<$<CONFIG:Debug>:-fstack-protector-all>)
    if(RTXMC_WARNINGS_AS_ERRORS)
        target_compile_options(rtx-minecraft PRIVATE -Werror)
    endif()
endif()

if(RTXMC_ENABLE_ASAN)
    message(STATUS "Enabling AddressSanitizer + UBSan")
    if(MSVC)
        target_compile_options(rtx-minecraft PRIVATE /fsanitize=address)
    else()
        target_compile_options(rtx-minecraft PRIVATE -fsanitize=address,undefined)
        target_link_options(rtx-minecraft PRIVATE -fsanitize=address,undefined)
    endif()
endif()

# Visual Studio: make "Run" start the game instead of ALL_BUILD.
set_property(DIRECTORY ${PROJECT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT rtx-minecraft)
