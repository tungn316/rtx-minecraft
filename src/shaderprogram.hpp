#ifndef RTXMC_SHADERPROGRAM_HPP
#define RTXMC_SHADERPROGRAM_HPP

#include "drawable.hpp"
#include "glm_includes.hpp"

#include <glad/gl.h>
#include <filesystem>
#include <string>
#include <unordered_map>

// A linked vertex + fragment shader pair, which can draw Drawables.
//
// Ported from the template's ShaderProgram. Differences:
//   - .glsl files are read from the glsl/ folder on disk (the template compiled
//     them into the executable via glsl.qrc), so Reload() can pick up your
//     edits while the game runs. Game binds it to F5.
//   - uniform/attribute locations are asked from the linked program and cached,
//     instead of being parsed out of the GLSL source text.
//   - a uniform name that doesn't exist is reported once, not every frame.
class ShaderProgram {
public:
    ShaderProgram() = default;
    ~ShaderProgram();

    ShaderProgram(const ShaderProgram&) = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;
    ShaderProgram(ShaderProgram&&) = delete;
    ShaderProgram& operator=(ShaderProgram&&) = delete;

    // Compiles and links two shader files. Relative paths are looked up in the
    // glsl/ folder: Create("lambert.vert.glsl", "lambert.frag.glsl").
    // Throws std::runtime_error carrying the GLSL compiler's message on failure.
    void Create(const std::string& vert_file, const std::string& frag_file);

    // Recompiles from the same files. On failure, prints the compiler message
    // and keeps the old program, so a typo doesn't kill the game.
    // A new program starts with every uniform at 0: set uniforms each frame
    // (as Game::PaintGL() does), not once at startup.
    bool Reload();

    // Deletes the GPU program. Also runs from the destructor.
    void Destroy();

    // Makes this the program that subsequent draw calls use.
    void UseMe() const;

    // Set a uniform variable. `name` must match the GLSL declaration.
    void SetUnifMat4(const std::string& name, const glm::mat4& m);
    void SetUnifVec2(const std::string& name, const glm::vec2& v);
    void SetUnifVec3(const std::string& name, const glm::vec3& v);
    void SetUnifVec4(const std::string& name, const glm::vec4& v);
    void SetUnifFloat(const std::string& name, float f);
    void SetUnifInt(const std::string& name, int i);
    // Sets name[offset] of a uniform int array (e.g. an array of texture slots).
    void SetUnifArrayInt(const std::string& name, int offset, int i);

    // Draws `d` with this program. Needs a vertex array object (VAO) to be
    // bound; Game::InitializeGL() binds one for the whole program.
    void Draw(Drawable& d);

    GLuint Handle() const { return m_prog; }

private:
    GLuint m_prog = 0;
    std::filesystem::path m_vert_path, m_frag_path;

    // Name -> location caches. -1 means "this program doesn't have it".
    std::unordered_map<std::string, GLint> m_unifs;
    std::unordered_map<std::string, GLint> m_attribs;

    GLint UniformLocation(const std::string& name);
    GLint AttribLocation(const std::string& name);
};

#endif // RTXMC_SHADERPROGRAM_HPP
