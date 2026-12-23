#include "wall.hpp"

#include <algorithm>

#include "geometry.hpp"
#include "gizmos.hpp"

Wall::Wall(Segment bottom, Segment top) {
    _segments = Segment::ToSegments({bottom.Start, bottom.End, top.End, top.Start, bottom.Start});
    _tangent = bottom.GetDirection();
    _normal = glm::cross(_tangent, glm::normalize(top.Start - bottom.Start));
    _bitangent = glm::cross(_normal, _tangent);
    _origin = bottom.Start;
    _width = bottom.GetLength();
    _height = glm::length(bottom.Start - top.Start);
    _bottom = bottom;
    _top = top;

    // Not the best solution to keeping track of free space, but i dont have time to write propper aligning system
    _space.push_back(0);
    _space.push_back(bottom.GetLength());

    _id = INSTANCE_COUNTER;
    INSTANCE_COUNTER++;
}

std::shared_ptr<Mesh> Wall::GetMesh() {
    return geo::Fill(_segments, _normal, _tangent);
}

std::vector<Segment> Wall::GetSegments() {
    return _segments;
}

glm::vec3 Wall::ToWallSpace(glm::vec2 position) {
    auto wallTransform = glm::mat3(_tangent, _bitangent, _normal);
    return _origin + wallTransform * glm::vec3(position, 0);
}

std::vector<glm::vec2> Wall::GetFreeSpace() {
    std::vector<glm::vec2> spaces;
    for (int i = 0; i < _space.size() - 1; i += 2) {
        spaces.emplace_back(_space[i], _space[i + 1]);
    }
    return spaces;
}

void Wall::TakeSpace(float from, float to) {
    for (int i = 0; i < _space.size() - 1; i += 2) {
        if (!(from > _space[i] && to < _space[i + 1])) {
            continue;
        }

        _space.emplace(_space.begin() + i + 1, from);
        _space.emplace(_space.begin() + i + 2, to);
        return;
    }
}

void Wall::AddCutout(glm::vec2 position, glm::vec2 size) {
    auto half = size / 2.0f;
    // AddCutout({
    //     position + glm::vec2(0, 0),
    //     position + glm::vec2(0, size.y),
    //     position + glm::vec2(size.x, size.y),
    //     position + glm::vec2(size.x, 0)
    // });

    AddCutout({
        position + glm::vec2(-half.x, -half.y),
        position + glm::vec2(-half.x, half.y),
        position + glm::vec2(half.x, half.y),
        position + glm::vec2(half.x, -half.y)
    });
}

void Wall::AddCutout(const std::vector<glm::vec2> &points) {
    std::vector<glm::vec3> wallPoints;
    for (const auto& point: points) {
        wallPoints.push_back(ToWallSpace(point));
    }

    auto splicePoint = ToWallSpace(points.front());
    wallPoints.push_back(splicePoint);
    auto cutout = Segment::ToSegments(wallPoints);

    auto spliceSegment = std::min_element(_segments.begin(), _segments.end(), [splicePoint](const Segment& a, const Segment& b) {
        return glm::distance(a.End, splicePoint) < glm::distance(b.End, splicePoint);
    });

    cutout.emplace(cutout.begin(), spliceSegment->End, splicePoint);
    cutout.emplace_back(splicePoint, spliceSegment->End);
    _segments.insert(spliceSegment + 1, cutout.begin(), cutout.end());
}

std::shared_ptr<Mesh> Wall::GetMesh(std::vector<Wall> walls) {
    std::shared_ptr<Mesh> mesh = std::make_shared<Mesh>();
    for (auto& wall : walls) {
        mesh->Join(wall.GetMesh());
    }
    return mesh;
}
