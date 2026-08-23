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

RayHit BVH::intersect(const Ray& ray, const std::vector<Triangle>& triangles) const {
    RayHit best;
    traverse(m_root.get(), ray, triangles, best);
    return best;
}

void BVH::traverse(
    const BVHNode* node,
    const Ray& ray,
    const std::vector<Triangle>& triangles,
    RayHit& best)
{
    if (!node) return;

    float tMin, tMax;
    if (!node->aabb.intersect(ray, tMin, tMax)) return;
    if (tMin > best.t) return;  // 이미 찾은 것보다 먼 박스는 자식까지 볼 필요 없음 (가지치기)

    if (node->isLeaf()) {
        for (int idx : node->triangleIndices) {
            float t, u, v;
            if (triangles[idx].intersect(ray, t, u, v) && t < best.t) {
                best.hit = true;
                best.t = t;
                best.triangleIndex = idx;
            }
        }
        return;
    }

    traverse(node->left.get(), ray, triangles, best);
    traverse(node->right.get(), ray, triangles, best);
}

std::vector<AABB> BVH::collectAABBsAtDepth(int targetDepth) const {
    std::vector<AABB> out;
    collectAABBsAtDepth(m_root.get(), 0, targetDepth, out);
    return out;
}

void BVH::collectAABBsAtDepth(
    const BVHNode* node,
    int currentDepth,
    int targetDepth,
    std::vector<AABB>& out)
{
    if (!node) return;

    if (currentDepth == targetDepth || node->isLeaf()) {
        out.push_back(node->aabb);
        return;
    }

    collectAABBsAtDepth(node->left.get(), currentDepth + 1, targetDepth, out);
    collectAABBsAtDepth(node->right.get(), currentDepth + 1, targetDepth, out);
}

RayHit BVH::bruteForceIntersect(const Ray& ray, const std::vector<Triangle>& triangles) {
    RayHit best;
    for (size_t idx = 0; idx < triangles.size(); ++idx) {
        float t, u, v;
        if (triangles[idx].intersect(ray, t, u, v) && t < best.t) {
            best.hit = true;
            best.t = t;
            best.triangleIndex = (int)idx;
        }
    }
    return best;
}
