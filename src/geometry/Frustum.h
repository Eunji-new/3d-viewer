#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_access.hpp>

#include "AABB.h"

// 평면 하나: normal·point + d = 0 을 만족하는 점들의 집합.
// normal은 항상 Frustum "안쪽"을 향하도록 만들어서, signedDistance >= 0이면 안쪽이라고 판정한다.
struct Plane {
    glm::vec3 normal;
    float d;

    float signedDistance(const glm::vec3& point) const {
        return glm::dot(normal, point) + d;
    }
};

enum class FrustumTestResult {
    Outside,    // 완전히 밖 (그리지 않아도 됨)
    Inside,     // 완전히 안 (그대로 그림)
    Intersect,  // 걸침 (자식까지 계속 검사해야 함 — BVH Culling에서 씀)
};

struct Frustum {
    // Left, Right, Bottom, Top, Near, Far 순서
    Plane planes[6];

    // Projection*View(OpenGL 컬럼벡터 관례) 결합 행렬에서 6개 평면을 뽑아낸다 (Gribb & Hartmann 방식).
    // clip = M * v 이고, clip.x = row0·v, clip.y = row1·v, clip.z = row2·v, clip.w = row3·v
    // (row_r · v = sum_c M[r][c]*v[c]). OpenGL의 클리핑 조건이 -w <= x,y,z <= w 이므로,
    // 예를 들어 Left는 "x+w >= 0" 즉 (row0+row3)·v >= 0 — 이 계수 벡터가 그대로 Left 평면 방정식이다.
    // 주의: GLM은 열 우선 저장이라 m[i]는 i번째 "열"이다 — 여기 필요한 건 "행"이라 glm::row로 뽑아야 함
    // (열을 그대로 썼다가 실제로 틀린 평면이 나왔던 실수 — 그래서 이 주석을 남김).
    static Frustum fromViewProjection(const glm::mat4& m) {
        glm::vec4 row0 = glm::row(m, 0);
        glm::vec4 row1 = glm::row(m, 1);
        glm::vec4 row2 = glm::row(m, 2);
        glm::vec4 row3 = glm::row(m, 3);

        Frustum f;
        f.setPlane(0, row3 + row0);  // Left:   x + w >= 0
        f.setPlane(1, row3 - row0);  // Right:  w - x >= 0
        f.setPlane(2, row3 + row1);  // Bottom: y + w >= 0
        f.setPlane(3, row3 - row1);  // Top:    w - y >= 0
        f.setPlane(4, row3 + row2);  // Near:   z + w >= 0
        f.setPlane(5, row3 - row2);  // Far:    w - z >= 0
        return f;
    }

    // 모든 평면 안쪽에 있는 점인지 (하나라도 밖이면 밖)
    bool containsPoint(const glm::vec3& point) const {
        for (const Plane& p : planes) {
            if (p.signedDistance(point) < 0.0f) return false;
        }
        return true;
    }

    // AABB 8개 꼭짓점을 다 검사하지 않고, 평면마다 "가장 유리한 꼭짓점(p-vertex)"과
    // "가장 불리한 꼭짓점(n-vertex)"만 봐서 Outside/Inside/Intersect를 판정한다.
    // (normal이 향하는 쪽으로 최대/최소인 꼭짓점 — 축마다 normal 부호로 min/max를 고르면 됨)
    FrustumTestResult testAABB(const AABB& box) const {
        bool intersectsAny = false;

        for (const Plane& p : planes) {
            glm::vec3 pVertex(
                p.normal.x >= 0.0f ? box.max.x : box.min.x,
                p.normal.y >= 0.0f ? box.max.y : box.min.y,
                p.normal.z >= 0.0f ? box.max.z : box.min.z);
            if (p.signedDistance(pVertex) < 0.0f) {
                return FrustumTestResult::Outside;  // 가장 유리한 꼭짓점마저 밖이면 상자 전체가 밖
            }

            glm::vec3 nVertex(
                p.normal.x >= 0.0f ? box.min.x : box.max.x,
                p.normal.y >= 0.0f ? box.min.y : box.max.y,
                p.normal.z >= 0.0f ? box.min.z : box.max.z);
            if (p.signedDistance(nVertex) < 0.0f) {
                intersectsAny = true;  // 가장 불리한 꼭짓점은 밖 -> 이 평면에 걸쳐 있음
            }
        }

        return intersectsAny ? FrustumTestResult::Intersect : FrustumTestResult::Inside;
    }

private:
    void setPlane(int index, glm::vec4 coeffs) {
        float len = glm::length(glm::vec3(coeffs));
        planes[index].normal = glm::vec3(coeffs) / len;
        planes[index].d = coeffs.w / len;
    }
};
