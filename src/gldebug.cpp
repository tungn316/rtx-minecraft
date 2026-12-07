#include "gldebug.hpp"

#include <glad/gl.h>

#include <iomanip>
#include <iostream>

namespace {

const char* GlString(GLenum name)
{
    const GLubyte* s = glGetString(name);
    return s != nullptr ? reinterpret_cast<const char*>(s) : "(unknown)";
}

const char* DebugSourceName(GLenum source)
{
    switch (source) {
    case GL_DEBUG_SOURCE_API: return "API";
    case GL_DEBUG_SOURCE_WINDOW_SYSTEM: return "window system";
    case GL_DEBUG_SOURCE_SHADER_COMPILER: return "shader compiler";
    case GL_DEBUG_SOURCE_THIRD_PARTY: return "third party";
    case GL_DEBUG_SOURCE_APPLICATION: return "application";
    default: return "other";
    }
}

const char* DebugTypeName(GLenum type)
{
    switch (type) {
    case GL_DEBUG_TYPE_ERROR: return "error";
    case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: return "deprecated";
    case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR: return "undefined behaviour";
    case GL_DEBUG_TYPE_PORTABILITY: return "portability";
    case GL_DEBUG_TYPE_PERFORMANCE: return "performance";
    case GL_DEBUG_TYPE_MARKER: return "marker";
    default: return "other";
    }
}

const char* DebugSeverityName(GLenum severity)
{
    switch (severity) {
    case GL_DEBUG_SEVERITY_HIGH: return "HIGH";
    case GL_DEBUG_SEVERITY_MEDIUM: return "medium";
    case GL_DEBUG_SEVERITY_LOW: return "low";
    default: return "info";
    }
}

// NOLINTNEXTLINE(readability-function-size): OpenGL dictates these parameters
void GLAD_API_PTR DebugCallback(GLenum source, GLenum type, GLuint id, GLenum severity,
                                GLsizei /*length*/, const GLchar* message, const void* /*userParam*/)
{
    if (severity == GL_DEBUG_SEVERITY_NOTIFICATION) {
        return; // informational driver chatter
    }
    if (source == GL_DEBUG_SOURCE_SHADER_COMPILER) {
        return; // ShaderProgram already reports these, with the file name
    }
    std::cerr << "[OpenGL " << DebugSeverityName(severity) << "] " << DebugTypeName(type) << ", from "
              << DebugSourceName(source) << " (id " << id << "): " << message << '\n';
    // ^ Put a breakpoint on this line. Debug output is synchronous (see below),
    //   so the call stack leads straight back to the offending gl* call.
}

const char* GlErrorName(GLenum error)
{
    switch (error) {
    case GL_INVALID_ENUM: return "GL_INVALID_ENUM";
    case GL_INVALID_VALUE: return "GL_INVALID_VALUE";
    case GL_INVALID_OPERATION: return "GL_INVALID_OPERATION";
    case GL_INVALID_FRAMEBUFFER_OPERATION: return "GL_INVALID_FRAMEBUFFER_OPERATION";
    case GL_OUT_OF_MEMORY: return "GL_OUT_OF_MEMORY";
    case GL_STACK_UNDERFLOW: return "GL_STACK_UNDERFLOW";
    case GL_STACK_OVERFLOW: return "GL_STACK_OVERFLOW";
    default: return "unknown error";
    }
}

} // namespace

void DebugContextVersion()
{
    GLint major = 0;
    GLint minor = 0;
    GLint flags = 0;
    glGetIntegerv(GL_MAJOR_VERSION, &major);
    glGetIntegerv(GL_MINOR_VERSION, &minor);
    glGetIntegerv(GL_CONTEXT_FLAGS, &flags);

    const bool is_debug = (static_cast<GLuint>(flags) & static_cast<GLuint>(GL_CONTEXT_FLAG_DEBUG_BIT)) != 0;
    std::cout << "OpenGL context:\n"
              << "  Version:  " << major << '.' << minor << " core" << (is_debug ? " (debug context)" : "") << '\n'
              << "  Vendor:   " << GlString(GL_VENDOR) << '\n'
              << "  Renderer: " << GlString(GL_RENDERER) << '\n'
              << "  Driver:   " << GlString(GL_VERSION) << '\n'
              << "  GLSL:     " << GlString(GL_SHADING_LANGUAGE_VERSION) << '\n';

    if (major == 4 && minor < 3) {
        std::cout << "  Note: below OpenGL 4.3, so no compute shaders, shader storage buffers "
                     "or debug output.\n";
    }
}

bool EnableGLDebugOutput()
{
    if (GLAD_GL_VERSION_4_3 == 0 && GLAD_GL_KHR_debug == 0) {
        return false;
    }
    glEnable(GL_DEBUG_OUTPUT);
    // Synchronous: the callback runs inside the gl* call that caused the
    // message, instead of later on another thread.
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glDebugMessageCallback(DebugCallback, nullptr);
    glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);
    return true;
}

void PrintGLErrorLog(std::source_location where)
{
    // glGetError() returns one error at a time, oldest first, so drain them all.
    for (GLenum error = glGetError(); error != GL_NO_ERROR; error = glGetError()) {
        std::cerr << "OpenGL error 0x" << std::hex << std::uppercase << std::setw(4) << std::setfill('0') << error
                  << std::dec << std::nouppercase << std::setfill(' ') << ' ' << GlErrorName(error) << " at "
                  << where.file_name() << ':' << where.line() << " (in " << where.function_name() << ")\n";
    }
}
