#include "Scene.h"

SceneObject* Scene::addObject(
    Mesh* mesh,
    SceneObject* parent,
    glm::vec3 position,
    glm::vec3 rotation,
    glm::vec3 scale,
    const std::string& name)
{
    auto obj = std::make_unique<SceneObject>(mesh, position, rotation, scale);
    obj->parent = parent;
    obj->name = name;

    SceneObject* raw = obj.get();
    if (parent) parent->children.push_back(raw);

    m_objects.push_back(std::move(obj));
    return raw;
}
