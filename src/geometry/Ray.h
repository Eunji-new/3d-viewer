#pragma once

#include <glm/glm.hpp>

struct Ray {
    glm::vec3 origin;
    glm::vec3 direction;   // 단위 벡터로 정규화되어 있다고 가정 (t가 곧 실제 거리가 되도록)

    Ray(const glm::vec3& o, const glm::vec3& d) : origin(o), direction(d) {}
};
