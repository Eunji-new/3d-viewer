#pragma once

#include <string>
#include <vector>
#include <glm/glm.hpp>

#include "geometry/Mesh.h"
#include "geometry/AABB.h"

class SceneObject {
public:
    Mesh* mesh;  // 소유하지 않음 — 여러 SceneObject가 같은 Mesh를 공유할 수 있음
    std::string name;

    glm::vec3 position;  // 부모 기준 로컬 좌표 (Transform Hierarchy)
    glm::vec3 rotation;  // 오일러 각도(degree), x/y/z축 순서로 적용
    glm::vec3 scale;

    SceneObject* parent = nullptr;        // 소유하지 않음 — Scene이 실제 소유자
    std::vector<SceneObject*> children;   // 소유하지 않음

    explicit SceneObject(
        Mesh* mesh,
        glm::vec3 position = glm::vec3(0.0f),
        glm::vec3 rotation = glm::vec3(0.0f),
        glm::vec3 scale = glm::vec3(1.0f)
    );

    // 부모 기준 Local TRS 행렬 (Local 공간)
    glm::mat4 modelMatrix() const;

    // 루트까지 modelMatrix()를 누적한 행렬 (World 공간) — Local -> World
    glm::mat4 worldMatrix() const;

    // mesh의 로컬 AABB를 worldMatrix()로 변환한, 월드 공간 기준 AABB
    AABB worldAABB() const;
};
