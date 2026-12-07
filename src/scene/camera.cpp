#include "camera.hpp"

Camera::Camera(glm::vec3 pos)
    : Camera(400, 400, pos)
{}

Camera::Camera(unsigned int w, unsigned int h, glm::vec3 pos)
    : Entity(pos), m_fovy(45.F), m_width(w), m_height(h),
      m_near_clip(0.1F), m_far_clip(1000.F), m_aspect(static_cast<float>(w) / static_cast<float>(h))
{}

void Camera::SetWidthHeight(unsigned int w, unsigned int h)
{
    m_width = w;
    m_height = h;
    m_aspect = static_cast<float>(w) / static_cast<float>(h);
}

void Camera::Tick(float /*dt*/, const InputBundle& /*input*/)
{
    // Do nothing
}

glm::mat4 Camera::GetView() const
{
    return glm::lookAt(m_position, m_position + m_forward, m_up);
}

glm::mat4 Camera::GetProj() const
{
    return glm::perspective(glm::radians(m_fovy), m_aspect, m_near_clip, m_far_clip);
}

glm::mat4 Camera::GetViewProj() const
{
    return GetProj() * GetView();
}
