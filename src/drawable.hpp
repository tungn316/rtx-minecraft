#ifndef RTXMC_DRAWABLE_HPP
#define RTXMC_DRAWABLE_HPP

#include <glad/gl.h>
#include <unordered_map>

// The kinds of buffer a Drawable can own. ShaderProgram::Draw() knows which
// shader input each one feeds (POSITION -> vs_Pos, NORMAL -> vs_Nor, ...).
enum class BufferType : unsigned char {
    INDEX,                        // GLuint indices into the other buffers
    POSITION, NORMAL, COLOR, UV,  // one attribute per buffer
    INTERLEAVED,                  // several attributes packed into one buffer (not wired up yet)
};

// Anything that ShaderProgram::Draw() can render. A Drawable owns some
// vertex/index buffers (VBOs) on the GPU.
//
// To make something drawable: subclass this, override CreateVBOdata() to fill
// the buffers, and set m_index_counts[BufferType::INDEX] to the number of indices. WorldAxes
// (scene/worldaxes.cpp) is a small example to copy from.
//
// Ported from the template's Drawable. Differences:
//   - no OpenGLContext* constructor argument: with glad, gl* functions are global
//   - GenerateBuffer() on an existing buffer reuses it instead of leaking it,
//     so CreateVBOdata() can safely run again when the data changes
//   - not copyable: a copy would delete the same GPU buffers twice. Keep
//     Drawables in place or behind a uPtr (like the template's uPtr<Chunk>)
class Drawable {
protected:
    std::unordered_map<BufferType, GLuint> m_buf_handles; // OpenGL buffer names, by type
    // The length of the index buffer indicated by the key. Unless you have
    // more than one index buffer, this has just one entry: INDEX.
    std::unordered_map<BufferType, int> m_index_counts;

public:
    Drawable();
    virtual ~Drawable();

    Drawable(const Drawable&) = delete;
    Drawable& operator=(const Drawable&) = delete;
    Drawable(Drawable&&) = delete;
    Drawable& operator=(Drawable&&) = delete;

    // To be implemented by subclasses: fill the buffers with vertex data.
    virtual void CreateVBOdata() = 0;
    // Frees this Drawable's GPU buffers. Also runs from the destructor.
    virtual void DestroyVBOdata();

    // GL_TRIANGLES by default; WorldAxes returns GL_LINES.
    virtual GLenum DrawMode();
    // Number of indices to draw. -1 means CreateVBOdata() hasn't set it yet.
    int ElemCount(BufferType buf);

    // Creates the OpenGL buffer for `buf` (or keeps the existing one).
    void GenerateBuffer(BufferType buf);
    // Binds the buffer for `buf` to its target (GL_ELEMENT_ARRAY_BUFFER for
    // INDEX, GL_ARRAY_BUFFER otherwise). Returns false if it doesn't exist.
    bool BindBuffer(BufferType buf);
    bool HasBuffer(BufferType buf) const;
};

#endif // RTXMC_DRAWABLE_HPP
