#ifndef RTXMC_GLDEBUG_HPP
#define RTXMC_GLDEBUG_HPP

#include <source_location>

// OpenGL debugging helpers, ported from the template's OpenGLContext class.
// With glad, OpenGL functions are ordinary global functions, so these are too.

// Prints which OpenGL version, GPU and driver we got.
// Template: OpenGLContext::debugContextVersion()
void DebugContextVersion();

// Asks the driver to report OpenGL errors and warnings the moment they happen,
// with a readable message (GL 4.3+ or the KHR_debug extension). Much more
// useful than glGetError(): put a breakpoint in the callback in gldebug.cpp and
// the call stack shows exactly which gl* call was wrong.
// Returns false where unavailable (e.g. macOS, which stops at GL 4.1).
bool EnableGLDebugOutput();

// Prints every pending glGetError() code, with the file and line that called
// this. Use it to narrow down errors when debug output isn't available.
// Template: OpenGLContext::printGLErrorLog()
void PrintGLErrorLog(std::source_location where = std::source_location::current());

#endif // RTXMC_GLDEBUG_HPP
