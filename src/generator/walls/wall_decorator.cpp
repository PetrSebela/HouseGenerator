#include "wall_decorator.hpp"

WallDecorator::WallDecorator() {
}

void WallDecorator::RegisterDecorated(Wall wall) {
    _walls.push_back(wall);
}

void WallDecorator::RegisterDecorated(const std::vector<Wall> &wall) {
    _walls.insert(_walls.end(), wall.begin(), wall.end());
}

void WallDecorator::FlushRegistered() {
    _walls.clear();
}

std::vector<SceneObject> WallDecorator::GetDecoratedWalls() {
    std::shared_ptr<Mesh> mesh = std::make_shared<Mesh>();
    for (auto& wall : _walls) {
        mesh->Join(wall.GetMesh());
    }
    return {
        SceneObject(mesh, Shader::GetShaderByName("wall"))
    };
}
