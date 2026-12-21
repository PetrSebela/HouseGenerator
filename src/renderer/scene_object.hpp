#pragma once

#include "mesh.hpp"
#include "shader.hpp"
#include "camera.hpp"

/**
 * Represents object in scene
 */
class Mesh;

class SceneObject {
    std::shared_ptr<Mesh> _mesh;
    std::shared_ptr<Shader> _shader;
    glm::mat4x4 _modelMatrix = glm::identity<glm::mat4x4>();
    glm::vec3 _position = glm::vec3(0,0,0);
    glm::quat _rotation = glm::quat();
    glm::vec3 _scale = glm::vec3(1.0f);
    std::vector<SceneObject> _children;
    void UpdateModelMatrix();

public:
    SceneObject(std::shared_ptr<Mesh> mesh, std::shared_ptr<Shader> shader);
    SceneObject(std::vector<SceneObject> children);
    SceneObject() = default;
    ~SceneObject() = default;
    void SetMesh(std::shared_ptr<Mesh> mesh);
    void SetShader(std::shared_ptr<Shader> shader);
    void SetPosition(glm::vec3 rotation);
    void SetRotation(glm::vec3 rotation);
    void SetScale(glm::vec3 scale);
    void Align(glm::vec3 forward, glm::vec3 up);
    void Draw(glm::mat4 parentMatrix = glm::identity<glm::mat4>());
};