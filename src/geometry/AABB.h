#pragma once

#include <algorithm>
#include <limits>
#include <glm/glm.hpp>

#include "Ray.h"

struct AABB {
    glm::vec3 min;
    glm::vec3 max;

    glm::vec3 center() const { return (min + max) * 0.5f; }
    glm::vec3 size() const { return max - min; }

    // Slab method: 세 축의 slab에 동시에 들어가 있는 구간이 있는지 확인
    bool intersect(const Ray& ray, float& tMin, float& tMax) const {
        tMin = 0.0f;
        tMax = std::numeric_limits<float>::max();

        for (int axis = 0; axis < 3; ++axis) {
            float invD = 1.0f / ray.direction[axis];  // direction이 0이어도 IEEE 규칙상 +-inf로 안전하게 처리됨
            float t1 = (min[axis] - ray.origin[axis]) * invD;
            float t2 = (max[axis] - ray.origin[axis]) * invD;
            if (invD < 0.0f) std::swap(t1, t2);

            tMin = std::max(tMin, t1);
            tMax = std::min(tMax, t2);
            if (tMax < tMin) return false;
        }
        return true;
    }
};
