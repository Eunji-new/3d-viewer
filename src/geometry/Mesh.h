#pragma once

#include <vector>
#include <glm/glm.hpp>

#include "AABB.h"

struct Vertex {
    glm::vec3 position;
};

class Mesh {
public:
    Mesh(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices);
    ~Mesh();

    void draw() const;

    const AABB& aabb() const { return m_aabb; }

private:
    unsigned int m_VAO;
    unsigned int m_VBO;
    unsigned int m_EBO;
    unsigned int m_indexCount;
    AABB m_aabb;
};
