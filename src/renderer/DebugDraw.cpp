#include "DebugDraw.h"

#include <OpenGL/gl3.h>

DebugDraw::DebugDraw() {
    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

DebugDraw::~DebugDraw() {
    glDeleteBuffers(1, &m_vbo);
    glDeleteVertexArrays(1, &m_vao);
}

void DebugDraw::setLines(const std::vector<glm::vec3>& points) {
    m_vertexCount = (int)points.size();
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    // 매 프레임 라인이 바뀌므로(오브젝트 회전) GL_DYNAMIC_DRAW로 재업로드
    glBufferData(GL_ARRAY_BUFFER, points.size() * sizeof(glm::vec3), points.data(), GL_DYNAMIC_DRAW);
}

void DebugDraw::draw() const {
    if (m_vertexCount == 0) return;
    glBindVertexArray(m_vao);
    glDrawArrays(GL_LINES, 0, m_vertexCount);
    glBindVertexArray(0);
}
