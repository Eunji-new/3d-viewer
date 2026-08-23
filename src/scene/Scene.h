#pragma once

#include <memory>
#include <vector>
#include <glm/glm.hpp>

#include "SceneObject.h"

class Mesh;

// SceneObject들을 소유하고 Parent-Child 관계로 묶어서 관리한다.
// unique_ptr에 담아 벡터가 재할당돼도 SceneObject의 주소(부모/자식 포인터)가 바뀌지 않게 한다.
class Scene {
public:
    SceneObject* addObject(
        Mesh* mesh,
        SceneObject* parent = nullptr,
        glm::vec3 position = glm::vec3(0.0f),
        glm::vec3 rotation = glm::vec3(0.0f),
        glm::vec3 scale = glm::vec3(1.0f),
        const std::string& name = "");

    const std::vector<std::unique_ptr<SceneObject>>& objects() const { return m_objects; }

private:
    std::vector<std::unique_ptr<SceneObject>> m_objects;
};
