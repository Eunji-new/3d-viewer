#pragma once

#include <glm/glm.hpp>

struct GLFWwindow;

class Camera {
public:
    explicit Camera(glm::vec3 position);

    glm::mat4 viewMatrix() const;

    void processKeyboard(GLFWwindow* window, float deltaTime);
    void processMouseMovement(float xoffset, float yoffset);

private:
    glm::vec3 m_position;
    glm::vec3 m_front;
    glm::vec3 m_up;
    glm::vec3 m_right;

    float m_yaw;
    float m_pitch;

    void updateVectors();
};
