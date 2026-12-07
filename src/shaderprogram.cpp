#include "shaderprogram.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

#ifndef RTXMC_SHADER_DIR // normally set by CMakeLists.txt
#define RTXMC_SHADER_DIR "glsl"
#endif

namespace {

std::filesystem::path ResolveShaderPath(const std::string& file)
{
    const std::filesystem::path path(file);
    return path.is_absolute() ? path : std::filesystem::path(RTXMC_SHADER_DIR) / path;
}

std::string ReadTextFile(const std::filesystem::path& path)
{
    const std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw std::runtime_error("Could not open shader file " + path.string());
    }
    std::ostringstream contents;
    contents << in.rdbuf();
    return contents.str();
}

std::string ShaderInfoLog(GLuint shader)
{
    GLint length = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    std::string log(static_cast<size_t>(std::max(length, 1)), '\0');
    GLsizei written = 0;
    glGetShaderInfoLog(shader, static_cast<GLsizei>(log.size()), &written, log.data());
    log.resize(static_cast<size_t>(written));
    return log;
}

std::string ProgramInfoLog(GLuint program)
{
    GLint length = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
    std::string log(static_cast<size_t>(std::max(length, 1)), '\0');
    GLsizei written = 0;
    glGetProgramInfoLog(program, static_cast<GLsizei>(log.size()), &written, log.data());
    log.resize(static_cast<size_t>(written));
    return log;
}

// Compiles one shader stage; throws with the compiler's message on failure.
GLuint CompileShader(GLenum stage, const std::filesystem::path& path)
{
    const std::string source = ReadTextFile(path);
    const char* text = source.c_str();

    const GLuint shader = glCreateShader(stage);
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled == GL_FALSE) {
        const std::string log = ShaderInfoLog(shader);
        glDeleteShader(shader);
        throw std::runtime_error("GLSL compile error in " + path.string() + ":\n" + log);
    }
    return shader;
}

GLuint LinkProgram(const std::filesystem::path& vert_path, const std::filesystem::path& frag_path)
{
    const GLuint vert = CompileShader(GL_VERTEX_SHADER, vert_path);
    GLuint frag = 0;
    try {
        frag = CompileShader(GL_FRAGMENT_SHADER, frag_path);
    } catch (...) {
        glDeleteShader(vert);
        throw;
    }

    const GLuint program = glCreateProgram();
    glAttachShader(program, vert);
    glAttachShader(program, frag);
    glLinkProgram(program);
    // The linked program keeps everything it needs; the shader objects can go.
    glDetachShader(program, vert);
    glDetachShader(program, frag);
    glDeleteShader(vert);
    glDeleteShader(frag);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked == GL_FALSE) {
        const std::string log = ProgramInfoLog(program);
        glDeleteProgram(program);
        throw std::runtime_error("GLSL link error (" + vert_path.filename().string() + " + " +
                                 frag_path.filename().string() + "):\n" + log);
    }
    return program;
}

} // namespace

ShaderProgram::~ShaderProgram()
{
    Destroy();
}

void ShaderProgram::Create(const std::string& vert_file, const std::string& frag_file)
{
    m_vert_path = ResolveShaderPath(vert_file);
    m_frag_path = ResolveShaderPath(frag_file);
    const GLuint program = LinkProgram(m_vert_path, m_frag_path); // throws on failure
    Destroy();
    m_prog = program;
}

bool ShaderProgram::Reload()
{
    try {
        const GLuint program = LinkProgram(m_vert_path, m_frag_path);
        Destroy();
        m_prog = program;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Shader reload failed, still using the previous version.\n" << e.what() << '\n';
        return false;
    }
}

void ShaderProgram::Destroy()
{
    if (m_prog != 0) {
        glDeleteProgram(m_prog);
        m_prog = 0;
    }
    m_unifs.clear();
    m_attribs.clear();
}

void ShaderProgram::UseMe() const
{
    glUseProgram(m_prog);
}

GLint ShaderProgram::UniformLocation(const std::string& name)
{
    if (auto it = m_unifs.find(name); it != m_unifs.end()) {
        return it->second;
    }
    GLint location = glGetUniformLocation(m_prog, name.c_str());
    if (location == -1) {
        std::cerr << "Warning: shader program (" << m_vert_path.filename().string() << " + "
                  << m_frag_path.filename().string() << ") has no uniform \"" << name
                  << "\". Misspelt? Or declared but never used, so the GLSL compiler removed it?\n";
    }
    m_unifs.emplace(name, location);
    return location;
}

GLint ShaderProgram::AttribLocation(const std::string& name)
{
    if (auto it = m_attribs.find(name); it != m_attribs.end()) {
        return it->second;
    }
    // -1 is normal here: not every shader uses every attribute (flat has no vs_Nor).
    GLint location = glGetAttribLocation(m_prog, name.c_str());
    m_attribs.emplace(name, location);
    return location;
}

void ShaderProgram::SetUnifMat4(const std::string& name, const glm::mat4& m)
{
    UseMe();
    if (const GLint location = UniformLocation(name); location != -1) {
        glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(m));
    }
}

void ShaderProgram::SetUnifVec2(const std::string& name, const glm::vec2& v)
{
    UseMe();
    if (const GLint location = UniformLocation(name); location != -1) {
        glUniform2fv(location, 1, glm::value_ptr(v));
    }
}

void ShaderProgram::SetUnifVec3(const std::string& name, const glm::vec3& v)
{
    UseMe();
    if (const GLint location = UniformLocation(name); location != -1) {
        glUniform3fv(location, 1, glm::value_ptr(v));
    }
}

void ShaderProgram::SetUnifVec4(const std::string& name, const glm::vec4& v)
{
    UseMe();
    if (const GLint location = UniformLocation(name); location != -1) {
        glUniform4fv(location, 1, glm::value_ptr(v));
    }
}

void ShaderProgram::SetUnifFloat(const std::string& name, float f)
{
    UseMe();
    if (const GLint location = UniformLocation(name); location != -1) {
        glUniform1f(location, f);
    }
}

void ShaderProgram::SetUnifInt(const std::string& name, int i)
{
    UseMe();
    if (const GLint location = UniformLocation(name); location != -1) {
        glUniform1i(location, i);
    }
}

void ShaderProgram::SetUnifArrayInt(const std::string& name, int offset, int i)
{
    SetUnifInt(name + "[" + std::to_string(offset) + "]", i);
}

void ShaderProgram::Draw(Drawable& d)
{
    if (d.ElemCount(BufferType::INDEX) < 0) {
        throw std::invalid_argument(
            "Attempting to draw a Drawable that has not initialized its index count! "
            "Set m_index_counts[BufferType::INDEX] to the length of your index array in CreateVBOdata().");
    }
    UseMe();

    // Feeds one of the Drawable's buffers into the shader input with the given
    // name ("in vec4 vs_Pos;"), if both exist. Returns the attribute location,
    // or -1 if it was skipped.
    auto bind_attribute = [&](BufferType buf, const char* attrib_name, GLint floats_per_vertex) {
        const GLint location = AttribLocation(attrib_name);
        if (location == -1 || !d.BindBuffer(buf)) {
            return -1;
        }
        glEnableVertexAttribArray(static_cast<GLuint>(location));
        glVertexAttribPointer(static_cast<GLuint>(location), floats_per_vertex, GL_FLOAT, GL_FALSE, 0, nullptr);
        return location;
    };

    const GLint pos = bind_attribute(BufferType::POSITION, "vs_Pos", 4);
    const GLint nor = bind_attribute(BufferType::NORMAL, "vs_Nor", 4);
    const GLint col = bind_attribute(BufferType::COLOR, "vs_Col", 4);
    // TODO(you): when your Chunk stores UVs, or packs everything into one
    // INTERLEAVED buffer, connect those here. glVertexAttribPointer's `stride`
    // and `pointer` arguments are what make interleaving work.

    // Bind the index buffer and draw from it. This runs the shader program,
    // which reads the vertex buffers bound above.
    d.BindBuffer(BufferType::INDEX);
    glDrawElements(d.DrawMode(), d.ElemCount(BufferType::INDEX), GL_UNSIGNED_INT, nullptr);

    for (const GLint location : {pos, nor, col}) {
        if (location != -1) {
            glDisableVertexAttribArray(static_cast<GLuint>(location));
        }
    }
}
