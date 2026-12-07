#include "worldaxes.hpp"
#include "glm_includes.hpp"

#include <array>

void WorldAxes::CreateVBOdata()
{
    // Each pair of indices is one line (see DrawMode()).
    const std::array<GLuint, 6> idx = {0, 1, 2, 3, 4, 5};
    const std::array<glm::vec4, 6> pos = {glm::vec4(0, 0, 0, 1), glm::vec4(1, 0, 0, 1),
                                          glm::vec4(0, 0, 0, 1), glm::vec4(0, 1, 0, 1),
                                          glm::vec4(0, 0, 0, 1), glm::vec4(0, 0, 1, 1)};
    const std::array<glm::vec4, 6> col = {glm::vec4(1, 0, 0, 1), glm::vec4(1, 0, 0, 1),
                                          glm::vec4(0, 1, 0, 1), glm::vec4(0, 1, 0, 1),
                                          glm::vec4(0, 0, 1, 1), glm::vec4(0, 0, 1, 1)};

    m_index_counts[BufferType::INDEX] = 6;

    // For each buffer: create it on the GPU, bind it, then copy our data in.
    GenerateBuffer(BufferType::INDEX);
    BindBuffer(BufferType::INDEX);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx.data(), GL_STATIC_DRAW);

    GenerateBuffer(BufferType::POSITION);
    BindBuffer(BufferType::POSITION);
    glBufferData(GL_ARRAY_BUFFER, sizeof(pos), pos.data(), GL_STATIC_DRAW);

    GenerateBuffer(BufferType::COLOR);
    BindBuffer(BufferType::COLOR);
    glBufferData(GL_ARRAY_BUFFER, sizeof(col), col.data(), GL_STATIC_DRAW);
}

GLenum WorldAxes::DrawMode()
{
    return GL_LINES;
}
