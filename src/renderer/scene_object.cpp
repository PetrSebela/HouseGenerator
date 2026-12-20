#include "scene_object.hpp"

#include "camera.hpp"
#include "editor/editor.hpp"

void SceneObject::UpdateModelMatrix() {
    _modelMatrix = glm::identity<glm::mat4>();
    _modelMatrix = glm::translate(_modelMatrix, _position);
    _modelMatrix *= glm::mat4_cast(_rotation);
    _modelMatrix = glm::scale(_modelMatrix, _scale);
}

SceneObject::SceneObject(std::shared_ptr<Mesh> mesh, std::shared_ptr<Shader> shader) {
    _mesh = mesh;
    _shader = shader;
}

SceneObject::SceneObject(std::vector<SceneObject> children) {
    _children = children;
}

void SceneObject::SetMesh(std::shared_ptr<Mesh> mesh) {
    _mesh = mesh;
}

void SceneObject::SetShader(std::shared_ptr<Shader> shader) {
    _shader = shader;
}

void SceneObject::SetPosition(glm::vec3 position) {
    _position = position;
}

void SceneObject::SetRotation(glm::vec3 rotation) {
    _rotation = glm::quat(glm::radians(rotation));
}

void SceneObject::SetScale(glm::vec3 scale) {
    _scale = scale;
}

void SceneObject::Align(glm::vec3 forward, glm::vec3 up) {
    auto right = glm::normalize(glm::cross(up, forward));
    auto upCorrected = glm::cross(forward, right);
    _rotation = glm::quat_cast(glm::mat3(
        right,
        upCorrected,
        forward)
    );
}

void SceneObject::Draw(glm::mat4 parentMatrix) {
    UpdateModelMatrix();

    // I would say this is kinda hacky
    // This violates shader bind model, but lets think of it as overloading

    auto worldMatrix = parentMatrix * _modelMatrix;
    if (_shader && _mesh) {
        if (Editor::GetInstance()->GetRenderPass() == Geometry) {
            _shader->Bind();
        }
        _shader->SetMatrix4x4Current("model", worldMatrix);
        _mesh->Draw();
    }

    for (auto& child : _children) {
        child.Draw(worldMatrix);
    }
}