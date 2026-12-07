#ifndef RTXMC_SCENE_CAMERA_HPP
#define RTXMC_SCENE_CAMERA_HPP

#include "glm_includes.hpp"
#include "scene/entity.hpp"

// A perspective-projection camera: an Entity that can produce the matrices for
// what it sees.
//
// Ported from the template's Camera. Additions: GetView() and GetProj() are
// available separately (a ray tracer needs their inverses to turn pixels into
// rays), and the field of view can be changed.
class Camera : public Entity {
private:
    float m_fovy;                   // vertical field of view, in degrees
    unsigned int m_width, m_height; // screen dimensions, in pixels
    float m_near_clip;              // near clip plane distance
    float m_far_clip;               // far clip plane distance
    float m_aspect;                 // aspect ratio (width / height)

public:
    explicit Camera(glm::vec3 pos);
    Camera(unsigned int w, unsigned int h, glm::vec3 pos);

    void SetWidthHeight(unsigned int w, unsigned int h);
    [[nodiscard]] unsigned int Width() const { return m_width; }
    [[nodiscard]] unsigned int Height() const { return m_height; }

    [[nodiscard]] float Fovy() const { return m_fovy; }
    void SetFovy(float degrees) { m_fovy = degrees; }

    // Does nothing: whatever owns the camera moves it (the debug controls in
    // Game today; in the template, the Player).
    void Tick(float dt, const InputBundle& input) override;

    [[nodiscard]] glm::mat4 GetView() const;     // world space -> camera space
    [[nodiscard]] glm::mat4 GetProj() const;     // camera space -> clip space
    [[nodiscard]] glm::mat4 GetViewProj() const; // GetProj() * GetView(); what the shaders call u_ViewProj
};

#endif // RTXMC_SCENE_CAMERA_HPP
