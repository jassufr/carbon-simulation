#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

namespace carbon {

class OrbitCamera {
public:
    OrbitCamera(float distance = 4.6f, float yawRad = 0.72f, float pitchRad = 0.42f);

    void rotate(float dYaw, float dPitch);
    void zoom(float delta);
    void update(float dt);
    void reset();

    glm::vec3 position() const;
    glm::mat4 viewProjection(float aspect) const;
    float distance() const { return distance_; }

    bool autoOrbit = true;
    float autoOrbitSpeed = 0.22f;

private:
    float distance_;
    float yaw_;
    float pitch_;
};

} // namespace carbon
