#pragma once

#include <vector>
#include <glm/glm.hpp>

#include "AABB.h"
#include "Triangle.h"

struct Vertex {
    glm::vec3 position;
};

class Mesh {
public:
    Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
    ~Mesh();

    void draw() const;

    const AABB& aabb() const { return m_aabb; }
    const std::vector<Triangle>& triangles() const { return m_triangles; }

private:
    unsigned int m_VAO;
    unsigned int m_VBO;
    unsigned int m_EBO;
    unsigned int m_indexCount;
    AABB m_aabb;

    // CPU-side 사본: GPU 버퍼는 그리기 전용이라, BVH처럼 CPU에서 순회할 자료구조는 따로 들고 있어야 함
    std::vector<Vertex> m_vertices;
    std::vector<unsigned int> m_indices;
    std::vector<Triangle> m_triangles;
};
