#pragma once

#include <cmath>
#include <glm/glm.hpp>

#include "AABB.h"
#include "Ray.h"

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

    // Möller–Trumbore: Ray와 삼각형의 교차 여부 + t(Ray 위 거리) + u,v(배리센트릭 좌표)를 함께 계산
    bool intersect(const Ray& ray, float& t, float& u, float& v) const {
        const float EPSILON = 1e-6f;

        glm::vec3 e1 = v1 - v0;
        glm::vec3 e2 = v2 - v0;
        glm::vec3 pvec = glm::cross(ray.direction, e2);
        float det = glm::dot(e1, pvec);
        if (std::fabs(det) < EPSILON) return false;  // Ray가 삼각형 평면과 평행

        float invDet = 1.0f / det;
        glm::vec3 tvec = ray.origin - v0;
        u = glm::dot(tvec, pvec) * invDet;
        if (u < 0.0f || u > 1.0f) return false;

        glm::vec3 qvec = glm::cross(tvec, e1);
        v = glm::dot(ray.direction, qvec) * invDet;
        if (v < 0.0f || u + v > 1.0f) return false;

        t = glm::dot(e2, qvec) * invDet;
        return t > EPSILON;  // t <= 0이면 Ray 시작점 뒤쪽이라 무효
    }
};
