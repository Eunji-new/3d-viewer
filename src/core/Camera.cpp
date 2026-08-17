#include "Camera.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <glm/gtc/matrix_transform.hpp>

Camera::Camera(glm::vec3 position)
    : m_position(position)
    , m_up(0.0f, 1.0f, 0.0f)
    , m_yaw(-90.0f)   // -90도: 기본 정면이 -Z 방향을 보게 함
    , m_pitch(0.0f)
{
    updateVectors();
}

glm::mat4 Camera::viewMatrix() const {
    return glm::lookAt(m_position, m_position + m_front, m_up);
}

void Camera::processKeyboard(GLFWwindow* window, float deltaTime) {
    float speed = 2.5f * deltaTime;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) m_position += speed * m_front;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) m_position -= speed * m_front;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) m_position -= speed * m_right;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) m_position += speed * m_right;
}

void Camera::processMouseMovement(float xoffset, float yoffset) {
    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    m_yaw += xoffset;
    m_pitch += yoffset;

    if (m_pitch > 89.0f) m_pitch = 89.0f;
    if (m_pitch < -89.0f) m_pitch = -89.0f;

    updateVectors();
}

void Camera::updateVectors() {
    glm::vec3 front;
    front.x = cos(glm::radians(m_yaw)) * cos(glm::radians(m_pitch));
    front.y = sin(glm::radians(m_pitch));
    front.z = sin(glm::radians(m_yaw)) * cos(glm::radians(m_pitch));
    m_front = glm::normalize(front);

    m_right = glm::normalize(glm::cross(m_front, glm::vec3(0.0f, 1.0f, 0.0f)));
    m_up = glm::normalize(glm::cross(m_right, m_front));
}
