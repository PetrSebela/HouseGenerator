#include "wall_decorator.hpp"

#include <algorithm>
#include <iostream>
#include <ostream>
#include <random>

#include "decoration.hpp"
#include "geometry.hpp"
#include "gizmos.hpp"
#include "random.hpp"
#include "utils.hpp"

WallDecorator::WallDecorator(std::shared_ptr<Generator> generator) {
    _generator = generator;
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

SceneObject WallDecorator::GenerateEntrance() {

    std::sort(_walls.begin(), _walls.end(),[](const Wall &a, const Wall &b) {return a.GetID() < b.GetID();});
    auto wallIndex = Utils::Mod(_generator->EntranceIndex, _generator->GetFootprintSize());
    auto& target = _walls[wallIndex];

    auto decoration = Decoration::GetDecorationByName("door");
    auto door = decoration.GetSceneObject();

    glm::vec2 location = glm::vec2(0.5,0.001);
    target.AddCutout(
        location + decoration.GetFootprint() / 2.0f,
        decoration.GetFootprint()
    );

    target.TakeSpace(location.x, location.x + decoration.GetFootprint().x);

    door.SetPosition(target.ToWallSpace(location + glm::vec2(decoration.GetFootprint().x / 2, 0)));
    door.Align(target.GetNormal(), target.GetBitangent());

    return door;
}

std::vector<SceneObject> WallDecorator::DistributeEven(Decoration decoration, Wall &wall) {
    std::vector<SceneObject> decorations;
    auto sceneObject = decoration.GetSceneObject();
    auto padding = decoration.GetPadding();
    auto footprint = decoration.GetFootprint();

    auto width = wall.GetWidth();
    auto count = glm::floor(width / (footprint.x + padding.x));
    auto spacing = (width - count * (footprint.x + padding.x)) / count / 2;

    auto offset = spacing + padding.x / 2;
    auto increment = 2 * spacing + padding.x + footprint.x;
    int instances = 0;

    for (const auto& space: wall.GetFreeSpace()) {
        // Skipping whitespaces
        while (offset < space.x) {
            offset += increment;
            instances++;
        }

        while (offset + footprint.x < space.y) {
            auto position = glm::vec2(offset, 2.05 - footprint.y);

            instances++;
            offset += increment;

            if (Random::GetReal(0,1) > _generator->WindowFillPercentage)
                continue;

            wall.AddCutout(
                position + footprint / 2.0f,
                footprint
            );

            sceneObject.SetPosition(wall.ToWallSpace(position + footprint / 2.0f));
            sceneObject.Align(wall.GetNormal(), wall.GetBitangent());
            decorations.push_back(sceneObject);
        }
    }

    return decorations;
}

std::vector<SceneObject> WallDecorator::PlaceRandom(Decoration decoration, Wall &wall, float height) {
    auto sceneObject = decoration.GetSceneObject();
    auto padding = decoration.GetPadding();
    auto footprint = decoration.GetFootprint();

    auto spaces = wall.GetFreeSpace();
    std::shuffle(spaces.begin(), spaces.end(), Random::GetGenerator());

    for (const auto& space : spaces) {
        auto width = space.y - space.x;
        if (width < footprint.x + padding.x)
            continue;

        auto offset = space.x + Random::GetReal(padding.x, width - footprint.x - padding.x);
        auto position = glm::vec2(offset + (footprint.x + padding.x) / 2.0f, height + (footprint.y + padding.y) / 2.0f);
        sceneObject.SetPosition(wall.ToWallSpace(position));
        sceneObject.Align(wall.GetNormal(), wall.GetBitangent());
        return {sceneObject};
    }
    return {};
}


std::vector<SceneObject> WallDecorator::GetDecoratedWalls() {
    std::vector<SceneObject> decorations;

    std::shuffle(_walls.begin(), _walls.end(), Random::GetGenerator());

    decorations.push_back(GenerateEntrance());

    auto window = Decoration::GetDecorationByName("window");
    auto aircon = Decoration::GetDecorationByName("aircon");
    auto vent = Decoration::GetDecorationByName("vent");

    // Place windows
    Random::Init(_generator->Seed);
    for (auto& wall : _walls) {
        decorations.emplace_back(DistributeEven(window, wall));
    }

    Random::Init(_generator->Seed);
    for (auto& wall : _walls) {
        if (Random::GetReal(0,1) > _generator->AirconProbability)
            continue;
        decorations.emplace_back(PlaceRandom(aircon, wall, 0));
    }

    for (auto& wall : _walls) {
        decorations.emplace_back(wall.GetMesh(), Shader::GetShaderByName("wall"));
    }

    return decorations;
}
