#include "graphics/Camera.hpp"
#include <algorithm>
#include <cmath>

namespace TileWeaver {
namespace Graphics {

Camera::Camera(glm::vec3 position, glm::vec3 up, float yaw, float pitch)
    : m_position(position),
      m_worldUp(up),
      m_yaw(yaw),
      m_pitch(pitch),
      m_movementSpeed(DEFAULT_SPEED),
      m_mouseSensitivity(DEFAULT_SENSITIVITY),
      m_zoom(DEFAULT_ZOOM),
      m_initialPosition(position),
      m_initialYaw(yaw),
      m_initialPitch(pitch),
      m_initialZoom(DEFAULT_ZOOM) {
    updateCameraVectors();
}

glm::mat4 Camera::getViewMatrix() const {
    return glm::lookAt(m_position, m_position + m_front, m_up);
}

glm::mat4 Camera::getProjectionMatrix(float aspectRatio, float nearPlane, float farPlane) const {
    return glm::perspective(glm::radians(m_zoom), aspectRatio, nearPlane, farPlane);
}

void Camera::processKeyboard(CameraMovement direction, float deltaTime) {
    float velocity = m_movementSpeed * deltaTime;
    if (direction == CameraMovement::Forward) {
        m_position += m_front * velocity;
    }
    if (direction == CameraMovement::Backward) {
        m_position -= m_front * velocity;
    }
    if (direction == CameraMovement::Left) {
        m_position -= m_right * velocity;
    }
    if (direction == CameraMovement::Right) {
        m_position += m_right * velocity;
    }
    if (direction == CameraMovement::Up) {
        m_position += m_worldUp * velocity;
    }
    if (direction == CameraMovement::Down) {
        m_position -= m_worldUp * velocity;
    }
}

void Camera::processMouseMovement(float xoffset, float yoffset, bool constrainPitch) {
    xoffset *= m_mouseSensitivity;
    yoffset *= m_mouseSensitivity;

    m_yaw += xoffset;
    m_pitch += yoffset;

    if (constrainPitch) {
        if (m_pitch > 89.0f) {
            m_pitch = 89.0f;
        }
        if (m_pitch < -89.0f) {
            m_pitch = -89.0f;
        }
    }

    updateCameraVectors();
}

void Camera::processMouseScroll(float yoffset) {
    m_zoom -= yoffset * 2.0f;
    if (m_zoom < 1.0f) {
        m_zoom = 1.0f;
    }
    if (m_zoom > 90.0f) {
        m_zoom = 90.0f;
    }
}

void Camera::setZoom(float zoom) {
    m_zoom = std::clamp(zoom, 1.0f, 90.0f);
}

void Camera::reset() {
    m_position = m_initialPosition;
    m_yaw = m_initialYaw;
    m_pitch = m_initialPitch;
    m_zoom = m_initialZoom;
    updateCameraVectors();
}

void Camera::updateCameraVectors() {
    glm::vec3 front;
    front.x = std::cos(glm::radians(m_yaw)) * std::cos(glm::radians(m_pitch));
    front.y = std::sin(glm::radians(m_pitch));
    front.z = std::sin(glm::radians(m_yaw)) * std::cos(glm::radians(m_pitch));
    m_front = glm::normalize(front);

    m_right = glm::normalize(glm::cross(m_front, m_worldUp));
    m_up = glm::normalize(glm::cross(m_right, m_front));
}

} // namespace Graphics
} // namespace TileWeaver

