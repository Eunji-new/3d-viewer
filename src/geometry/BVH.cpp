#include "BVH.h"

#include <algorithm>

BVH::BVH(const std::vector<Triangle>& triangles, int maxLeafTriangles) {
    std::vector<int> indices(triangles.size());
    for (size_t i = 0; i < triangles.size(); ++i) {
        indices[i] = (int)i;
    }
    m_root = build(triangles, std::move(indices), maxLeafTriangles);
}

AABB BVH::computeAABB(const std::vector<Triangle>& triangles, const std::vector<int>& indices) {
    AABB box = triangles[indices[0]].aabb;
    for (int idx : indices) {
        box.min = glm::min(box.min, triangles[idx].aabb.min);
        box.max = glm::max(box.max, triangles[idx].aabb.max);
    }
    return box;
}

int BVH::longestAxis(const AABB& box) {
    glm::vec3 extent = box.size();
    if (extent.x > extent.y && extent.x > extent.z) return 0;
    if (extent.y > extent.z) return 1;
    return 2;
}

std::unique_ptr<BVHNode> BVH::build(
    const std::vector<Triangle>& triangles,
    std::vector<int> indices,
    int maxLeafTriangles)
{
    auto node = std::make_unique<BVHNode>();
    node->aabb = computeAABB(triangles, indices);

    if ((int)indices.size() <= maxLeafTriangles) {
        node->triangleIndices = std::move(indices);
        return node;
    }

    int axis = longestAxis(node->aabb);
    std::sort(indices.begin(), indices.end(), [&](int a, int b) {
        return triangles[a].centroid[axis] < triangles[b].centroid[axis];
    });

    size_t mid = indices.size() / 2;
    std::vector<int> leftIndices(indices.begin(), indices.begin() + mid);
    std::vector<int> rightIndices(indices.begin() + mid, indices.end());

    node->left = build(triangles, std::move(leftIndices), maxLeafTriangles);
    node->right = build(triangles, std::move(rightIndices), maxLeafTriangles);
    return node;
}

int BVH::depthOf(const BVHNode* node) {
    if (!node) return 0;
    if (node->isLeaf()) return 1;
    return 1 + std::max(depthOf(node->left.get()), depthOf(node->right.get()));
}

int BVH::nodeCountOf(const BVHNode* node) {
    if (!node) return 0;
    return 1 + nodeCountOf(node->left.get()) + nodeCountOf(node->right.get());
}
