#include "render/Camera.hpp"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace carbon {

OrbitCamera::OrbitCamera(float distance, float yawRad, float pitchRad)
    : distance_(distance), yaw_(yawRad), pitch_(pitchRad) {}

void OrbitCamera::rotate(float dYaw, float dPitch) {
    yaw_ += dYaw;
    pitch_ = std::clamp(pitch_ + dPitch, -1.52f, 1.52f);
}

void OrbitCamera::zoom(float delta) {
    distance_ = std::clamp(distance_ * std::exp(-delta * 0.12f), 1.0f, 30.0f);
}

void OrbitCamera::update(float dt) {
    if (autoOrbit) {
        yaw_ += autoOrbitSpeed * dt;
    }
}

void OrbitCamera::reset() {
    distance_ = 4.6f;
    yaw_ = 0.72f;
    pitch_ = 0.42f;
}

glm::vec3 OrbitCamera::position() const {
    const float cp = std::cos(pitch_);
    return {
        distance_ * cp * std::sin(yaw_),
        distance_ * std::sin(pitch_),
        distance_ * cp * std::cos(yaw_)
    };
}

glm::mat4 OrbitCamera::viewProjection(float aspect) const {
    const glm::mat4 view = glm::lookAt(position(), glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::mat4 proj = glm::perspective(glm::radians(45.0f), std::max(aspect, 0.1f), 0.05f, 100.0f);
    return proj * view;
}

} // namespace carbon
