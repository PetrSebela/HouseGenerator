#include "wall_decorator.hpp"

#include <algorithm>
#include <iostream>
#include <ostream>
#include <random>

#include "decoration.hpp"
#include "geometry.hpp"
#include "gizmos.hpp"
#include "random.hpp"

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

SceneObject WallDecorator::GenerateEntrance() {
    glm::vec3 direction = glm::rotate(glm::identity<glm::mat4>(), glm::radians(EntranceDirection), glm::vec3(0,1,0)) * glm::vec4(0,0,1,1);

    glm::vec3 sum(0);
    for (const auto& wall : _walls) {
        sum += wall.GetOrigin();
    }
    auto center = sum / static_cast<float>(_walls.size());
    auto ray = Segment(center + direction * 25.0f, center - direction * 25.0f);

    // Choose closest segment
    int wallIndex = -1;
    float closestDistance = std::numeric_limits<float>::max();

    for (int i = 0; i < _walls.size(); i++) {

        auto wall = _walls[i];
        // This checks if two segments overlaps
        if (!geo::SegmentsIntersect(wall.GetBaseSegment(), ray)) {
            continue;
        }

        // This returns intersection point even if it lies outside segment bounds, kinda stupid i know :|
        auto intersection = geo::Intersection(wall.GetBaseSegment(), ray);
        auto distance = glm::distance(geo::Flatten(center + direction * 25.0f), intersection.point);

        if (distance < closestDistance) {
            closestDistance = distance;
            wallIndex = i;
        }
    }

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

    for (const auto& space: wall.GetFreeSpace()) {
        auto width = space.y - space.x;
        auto count = glm::floor(width / (footprint.x + padding.x));

        auto spacing = (width - padding.x - count * (footprint.x + padding.x)) / count / 2;
        auto offset = space.x + spacing + padding.x;

        for (auto i = 0; i < count; i++) {
            auto position = glm::vec2(offset, 2.05 - footprint.y);
            wall.AddCutout(
                position + footprint / 2.0f,
                footprint
            );

            sceneObject.SetPosition(wall.ToWallSpace(position + footprint / 2.0f));
            sceneObject.Align(wall.GetNormal(), wall.GetBitangent());
            decorations.push_back(sceneObject);

            offset += 2 * spacing;
            offset += padding.x;
            offset += footprint.x;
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
    for (auto& wall : _walls) {
        decorations.emplace_back(DistributeEven(window, wall));
    }

    for (int i = 0; i < 2; i++) {
        decorations.emplace_back(PlaceRandom(aircon, _walls[i], 0));
    }

    for (auto& wall : _walls) {
        decorations.emplace_back(wall.GetMesh(), Shader::GetShaderByName("wall"));
    }

    return decorations;
}
