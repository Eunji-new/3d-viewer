#pragma once

#include <vector>
#include <glm/glm.hpp>

// 색상 하나로 그리는 GL_LINES 디버그 렌더러 (BVH AABB 와이어프레임용)
class DebugDraw {
public:
    DebugDraw();
    ~DebugDraw();

    DebugDraw(const DebugDraw&) = delete;
    DebugDraw& operator=(const DebugDraw&) = delete;

    // points.size()는 짝수여야 하며, 연속된 두 점이 하나의 선분(GL_LINES)이 됨
    void setLines(const std::vector<glm::vec3>& points);
    void draw() const;

private:
    unsigned int m_vao = 0;
    unsigned int m_vbo = 0;
    int m_vertexCount = 0;
};
