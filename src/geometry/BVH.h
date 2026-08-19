#pragma once

#include <memory>
#include <vector>

#include "AABB.h"
#include "Triangle.h"

struct BVHNode {
    AABB aabb;                          // 이 노드 아래 모든 삼각형을 감싸는 박스

    std::unique_ptr<BVHNode> left;
    std::unique_ptr<BVHNode> right;

    std::vector<int> triangleIndices;   // Leaf일 때만 채워짐 (원본 triangles 배열의 인덱스)

    bool isLeaf() const { return left == nullptr && right == nullptr; }
};

class BVH {
public:
    explicit BVH(const std::vector<Triangle>& triangles, int maxLeafTriangles = 4);

    const BVHNode* root() const { return m_root.get(); }

    int depth() const { return depthOf(m_root.get()); }
    int nodeCount() const { return nodeCountOf(m_root.get()); }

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
};
