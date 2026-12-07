#include "entity.hpp"

namespace {

// Rotates the direction `v` by `degrees` about `axis`.
glm::vec3 Rotated(const glm::vec3& v, float degrees, const glm::vec3& axis)
{
    const glm::mat4 rot = glm::rotate(glm::mat4(1.F), glm::radians(degrees), axis);
    return {rot * glm::vec4(v, 0.F)};
}

constexpr glm::vec3 k_world_x(1, 0, 0);
constexpr glm::vec3 k_world_y(0, 1, 0);
constexpr glm::vec3 k_world_z(0, 0, 1);

} // namespace

Entity::Entity()
    : Entity(glm::vec3(0.F))
{}

Entity::Entity(glm::vec3 pos)
    : m_forward(0, 0, -1), m_right(1, 0, 0), m_up(0, 1, 0), m_position(pos)
{}

void Entity::MoveAlongVector(glm::vec3 dir)
{
    m_position += dir;
}

void Entity::MoveForwardLocal(float amount)
{
    m_position += amount * m_forward;
}

void Entity::MoveRightLocal(float amount)
{
    m_position += amount * m_right;
}

void Entity::MoveUpLocal(float amount)
{
    m_position += amount * m_up;
}

void Entity::MoveForwardGlobal(float amount)
{
    m_position += amount * k_world_z;
}

void Entity::MoveRightGlobal(float amount)
{
    m_position += amount * k_world_x;
}

void Entity::MoveUpGlobal(float amount)
{
    m_position += amount * k_world_y;
}

void Entity::RotateOnForwardLocal(float degrees)
{
    m_right = Rotated(m_right, degrees, m_forward);
    m_up = Rotated(m_up, degrees, m_forward);
    Orthonormalize();
}

void Entity::RotateOnRightLocal(float degrees)
{
    m_forward = Rotated(m_forward, degrees, m_right);
    m_up = Rotated(m_up, degrees, m_right);
    Orthonormalize();
}

void Entity::RotateOnUpLocal(float degrees)
{
    m_right = Rotated(m_right, degrees, m_up);
    m_forward = Rotated(m_forward, degrees, m_up);
    Orthonormalize();
}

void Entity::RotateOnForwardGlobal(float degrees)
{
    m_forward = Rotated(m_forward, degrees, k_world_z);
    m_right = Rotated(m_right, degrees, k_world_z);
    m_up = Rotated(m_up, degrees, k_world_z);
    Orthonormalize();
}

void Entity::RotateOnRightGlobal(float degrees)
{
    m_forward = Rotated(m_forward, degrees, k_world_x);
    m_right = Rotated(m_right, degrees, k_world_x);
    m_up = Rotated(m_up, degrees, k_world_x);
    Orthonormalize();
}

void Entity::RotateOnUpGlobal(float degrees)
{
    m_forward = Rotated(m_forward, degrees, k_world_y);
    m_right = Rotated(m_right, degrees, k_world_y);
    m_up = Rotated(m_up, degrees, k_world_y);
    Orthonormalize();
}

void Entity::Orthonormalize()
{
    m_forward = glm::normalize(m_forward);
    m_right = glm::normalize(glm::cross(m_forward, m_up));
    m_up = glm::cross(m_right, m_forward);
}
