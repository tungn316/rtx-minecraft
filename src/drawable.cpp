#include "drawable.hpp"

Drawable::Drawable()
{
    // -1 stops anyone from drawing a Drawable whose CreateVBOdata() hasn't run.
    m_index_counts[BufferType::INDEX] = -1;
}

Drawable::~Drawable()
{
    // Qualified: virtual calls in a destructor never reach a subclass anyway.
    Drawable::DestroyVBOdata();
}

void Drawable::DestroyVBOdata()
{
    for (auto& [type, handle] : m_buf_handles) {
        glDeleteBuffers(1, &handle);
    }
    m_buf_handles.clear();
    m_index_counts.clear();
    m_index_counts[BufferType::INDEX] = -1;
}

GLenum Drawable::DrawMode()
{
    // Every three indices in the INDEX buffer make one triangle.
    // (For a wireframe you would return GL_LINES and give pairs of indices.)
    return GL_TRIANGLES;
}

int Drawable::ElemCount(BufferType buf)
{
    auto it = m_index_counts.find(buf);
    return it != m_index_counts.end() ? it->second : -1;
}

void Drawable::GenerateBuffer(BufferType buf)
{
    if (!HasBuffer(buf)) {
        glGenBuffers(1, &m_buf_handles[buf]);
    }
}

bool Drawable::BindBuffer(BufferType buf)
{
    auto it = m_buf_handles.find(buf);
    if (it == m_buf_handles.end()) {
        return false;
    }
    // If you add another kind of index buffer, add it to this check too.
    glBindBuffer(buf == BufferType::INDEX ? GL_ELEMENT_ARRAY_BUFFER : GL_ARRAY_BUFFER, it->second);
    return true;
}

bool Drawable::HasBuffer(BufferType buf) const
{
    return m_buf_handles.contains(buf);
}
