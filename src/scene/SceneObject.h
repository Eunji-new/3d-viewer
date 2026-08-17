#pragma once

#include <glm/glm.hpp>

#include "geometry/Mesh.h"
#include "geometry/AABB.h"

class SceneObject {
public:
    Mesh* mesh;  // 소유하지 않음 — 여러 SceneObject가 같은 Mesh를 공유할 수 있음

    glm::vec3 position;
    glm::vec3 rotation;  // 오일러 각도(degree), x/y/z축 순서로 적용
    glm::vec3 scale;

    explicit SceneObject(
        Mesh* mesh,
        glm::vec3 position = glm::vec3(0.0f),
        glm::vec3 rotation = glm::vec3(0.0f),
        glm::vec3 scale = glm::vec3(1.0f)
    );

    glm::mat4 modelMatrix() const;

    // mesh의 로컬 AABB를 modelMatrix()로 변환한, 월드 공간 기준 AABB
    AABB worldAABB() const;
};
