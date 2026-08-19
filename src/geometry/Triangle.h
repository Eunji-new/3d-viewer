#pragma once

#include <glm/glm.hpp>

#include "AABB.h"

struct Triangle {
    glm::vec3 v0, v1, v2;
    glm::vec3 centroid;
    AABB aabb;

    Triangle(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c)
        : v0(a), v1(b), v2(c)
    {
        centroid = (v0 + v1 + v2) / 3.0f;
        aabb.min = glm::min(glm::min(v0, v1), v2);
        aabb.max = glm::max(glm::max(v0, v1), v2);
    }
};
