#pragma once

#include <limits>
#include <memory>
#include <vector>

#include "AABB.h"
#include "Ray.h"
#include "Triangle.h"

struct BVHNode {
    AABB aabb;                          // 이 노드 아래 모든 삼각형을 감싸는 박스

    std::unique_ptr<BVHNode> left;
    std::unique_ptr<BVHNode> right;

    std::vector<int> triangleIndices;   // Leaf일 때만 채워짐 (원본 triangles 배열의 인덱스)

    bool isLeaf() const { return left == nullptr && right == nullptr; }
};

struct RayHit {
    bool hit = false;
    float t = std::numeric_limits<float>::max();   // 카메라로부터의 거리 (작을수록 가까움)
    int triangleIndex = -1;
};

class BVH {
public:
    explicit BVH(const std::vector<Triangle>& triangles, int maxLeafTriangles = 4);

    const BVHNode* root() const { return m_root.get(); }

    int depth() const { return depthOf(m_root.get()); }
    int nodeCount() const { return nodeCountOf(m_root.get()); }

    RayHit intersect(const Ray& ray, const std::vector<Triangle>& triangles) const;

    // targetDepth의 노드 AABB를 모아서 반환 (시각화용). root가 depth 0.
    // 그 depth에 도달하기 전에 leaf가 나오면(트리가 불균형해서) 그 leaf도 포함시킴.
    std::vector<AABB> collectAABBsAtDepth(int targetDepth) const;

    // BVH 없이 모든 Triangle을 순회하는 선형 탐색 — BVH와의 탐색 성능 비교 기준선
    static RayHit bruteForceIntersect(const Ray& ray, const std::vector<Triangle>& triangles);

private:
    std::unique_ptr<BVHNode> m_root;

    static std::unique_ptr<BVHNode> build(
        const std::vector<Triangle>& triangles,
        std::vector<int> indices,
        int maxLeafTriangles);

    static AABB computeAABB(const std::vector<Triangle>& triangles, const std::vector<int>& indices);
    static int longestAxis(const AABB& box);

    static int depthOf(const BVHNode* node);
    static int nodeCountOf(const BVHNode* node);

    static void traverse(
        const BVHNode* node,
        const Ray& ray,
        const std::vector<Triangle>& triangles,
        RayHit& best);

    static void collectAABBsAtDepth(
        const BVHNode* node,
        int currentDepth,
        int targetDepth,
        std::vector<AABB>& out);
};
