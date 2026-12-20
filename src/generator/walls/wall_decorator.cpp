#include "wall_decorator.hpp"

#include "decoration.hpp"
#include "geometry.hpp"
#include "gizmos.hpp"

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
    auto gizmos = Gizmos::GetInstance();
    std::shared_ptr<Mesh> mesh = std::make_shared<Mesh>();
    std::vector<SceneObject> decorations;

    auto airconDecoration = Decoration::GetDecorationByName("aircon");
    auto aircon = airconDecoration.GetSceneObject();
    auto windowDecoration = Decoration::GetDecorationByName("window");
    auto window = windowDecoration.GetSceneObject();

    for (auto& wall : _walls) {
        wall.AddCutout(
            glm::vec2(1,0.9),
            windowDecoration.GetFootprint()
        );
        window.SetPosition(wall.ToWallSpace(glm::vec2(1,0.9) + windowDecoration.GetFootprint() / 2.0f));
        window.Align(wall.GetNormal(), wall.GetBitangent());
        decorations.push_back(window);

        auto point = wall.ToWallSpace(glm::vec2(4,1) + airconDecoration.GetFootprint() / 2.0f);
        aircon.SetPosition(point);
        aircon.Align(wall.GetTangent(), wall.GetBitangent());
        decorations.push_back(aircon);



        mesh->Join(wall.GetMesh());
    }

    decorations.emplace_back(mesh, Shader::GetShaderByName("wall"));
    return decorations;
}
