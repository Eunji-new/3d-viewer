#include "SceneObject.h"

#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>

SceneObject::SceneObject(Mesh* mesh, glm::vec3 position, glm::vec3 rotation, glm::vec3 scale)
    : mesh(mesh)
    , position(position)
    , rotation(rotation)
    , scale(scale)
{
}

glm::mat4 SceneObject::modelMatrix() const {
    glm::mat4 model = glm::translate(glm::mat4(1.0f), position);
    model = glm::rotate(model, glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, glm::radians(rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
    model = glm::scale(model, scale);
    return model;
}

glm::mat4 SceneObject::worldMatrix() const {
    // 부모가 있으면 부모의 World 행렬에 내 Local 행렬을 곱해서 누적 (Local -> World)
    return parent ? parent->worldMatrix() * modelMatrix() : modelMatrix();
}

AABB SceneObject::worldAABB() const {
    const AABB& local = mesh->aabb();
    glm::mat4 model = worldMatrix();

    // 로컬 AABB의 꼭짓점 8개를 전부 변환해서, 그 결과의 min/max를 새로 구함
    // (회전이 들어가면 변환된 상자가 축에 안 맞을 수 있어서, 꼭짓점 8개를 다 봐야 함)
    glm::vec3 corners[8] = {
        {local.min.x, local.min.y, local.min.z},
        {local.max.x, local.min.y, local.min.z},
        {local.min.x, local.max.y, local.min.z},
        {local.max.x, local.max.y, local.min.z},
        {local.min.x, local.min.y, local.max.z},
        {local.max.x, local.min.y, local.max.z},
        {local.min.x, local.max.y, local.max.z},
        {local.max.x, local.max.y, local.max.z},
    };

    glm::vec3 worldMin = glm::vec3(model * glm::vec4(corners[0], 1.0f));
    glm::vec3 worldMax = worldMin;
    for (int i = 1; i < 8; ++i) {
        glm::vec3 p = glm::vec3(model * glm::vec4(corners[i], 1.0f));
        worldMin = glm::min(worldMin, p);
        worldMax = glm::max(worldMax, p);
    }

    return AABB{worldMin, worldMax};
}
