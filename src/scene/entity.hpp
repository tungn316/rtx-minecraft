#ifndef RTXMC_SCENE_ENTITY_HPP
#define RTXMC_SCENE_ENTITY_HPP

#include "glm_includes.hpp"
#include "input.hpp"

// Something with a position and an orientation in the world: a small local
// coordinate system (forward / right / up axes plus an origin) that can be
// moved and rotated. In the template, Camera and Player both derive from it.
//
// Ported from the template's Entity. Differences:
//   - read-only access goes through Position(), Forward(), ... instead of the
//     template's `const glm::vec3& mcr_position` reference member
//   - the axes are re-orthonormalised after every rotation, so rounding
//     errors can't slowly skew them
//   - InputBundle now lives in input.hpp
class Entity {
protected:
    // The axes of our local coordinate system
    glm::vec3 m_forward, m_right, m_up;
    // The origin of our local coordinate system
    glm::vec3 m_position;

public:
    Entity();
    explicit Entity(glm::vec3 pos);
    virtual ~Entity() = default;

    Entity(const Entity&) = default;
    Entity& operator=(const Entity&) = default;
    Entity(Entity&&) = default;
    Entity& operator=(Entity&&) = default;

    // Advance this entity by dt seconds. Called from Game::Tick().
    virtual void Tick(float dt, const InputBundle& input) = 0;

    [[nodiscard]] const glm::vec3& Position() const { return m_position; }
    [[nodiscard]] const glm::vec3& Forward() const { return m_forward; }
    [[nodiscard]] const glm::vec3& Right() const { return m_right; }
    [[nodiscard]] const glm::vec3& Up() const { return m_up; }

    // Translate along the given vector
    virtual void MoveAlongVector(glm::vec3 dir);

    // Translate along one of our local axes
    virtual void MoveForwardLocal(float amount);
    virtual void MoveRightLocal(float amount);
    virtual void MoveUpLocal(float amount);

    // Translate along one of the world axes
    virtual void MoveForwardGlobal(float amount);
    virtual void MoveRightGlobal(float amount);
    virtual void MoveUpGlobal(float amount);

    // Rotate about one of our local axes (positive = counter-clockwise looking
    // down the axis, i.e. the right-hand rule)
    virtual void RotateOnForwardLocal(float degrees);
    virtual void RotateOnRightLocal(float degrees);
    virtual void RotateOnUpLocal(float degrees);

    // Rotate about one of the world axes
    virtual void RotateOnForwardGlobal(float degrees);
    virtual void RotateOnRightGlobal(float degrees);
    virtual void RotateOnUpGlobal(float degrees);

private:
    void Orthonormalize();
};

#endif // RTXMC_SCENE_ENTITY_HPP
