#include "wall_decorator.hpp"

#include <iostream>
#include <ostream>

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

    auto& closestWall = _walls[wallIndex];
    auto doorDecoration = Decoration::GetDecorationByName("door");
    auto door = doorDecoration.GetSceneObject();

    glm::vec2 location = glm::vec2(0.5,0.001);
    closestWall.AddCutout(
        location,
        doorDecoration.GetFootprint()
    );

    door.SetPosition(closestWall.ToWallSpace(location + glm::vec2(doorDecoration.GetFootprint().x / 2, 0)));
    door.Align(closestWall.GetNormal(), closestWall.GetBitangent());
    return door;
}

std::vector<SceneObject> WallDecorator::GetDecoratedWalls() {
    auto gizmos = Gizmos::GetInstance();
    std::vector<SceneObject> decorations;


    // std::unordered_map<Wall, std::vector<Decoration>> allocations;



    decorations.push_back(GenerateEntrance());

    // auto airconDecoration = Decoration::GetDecorationByName("aircon");
    // auto aircon = airconDecoration.GetSceneObject();
    //
    // auto windowDecoration = Decoration::GetDecorationByName("door");
    // auto window = windowDecoration.GetSceneObject();

    for (auto& wall : _walls) {
    // wall.AddCutout(
    //         glm::vec2(1 - 0.45,0.0001),
    //         windowDecoration.GetFootprint()
    //     );
    //     window.SetPosition(wall.ToWallSpace(glm::vec2(1,0)));
    //     window.Align(wall.GetNormal(), wall.GetBitangent());
    //     decorations.push_back(window);
    //
    //     auto point = wall.ToWallSpace(glm::vec2(4,1) + airconDecoration.GetFootprint() / 2.0f);
    //     aircon.SetPosition(point);
    //     aircon.Align(wall.GetTangent(), wall.GetBitangent());
    //     decorations.push_back(aircon);
    //
    //
    //
        decorations.emplace_back(wall.GetMesh(), Shader::GetShaderByName("wall"));
    }

    return decorations;
}
