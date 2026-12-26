#include "gabled_roof.hpp"

#include <algorithm>
#include <iostream>

#include "extruder.hpp"
#include "geometry.hpp"
#include "gizmos.hpp"
#include "scene_object.hpp"
#include "utils.hpp"

std::vector<glm::vec3> GabledRoof::FillRegions(glm::vec3 origin, glm::vec3 columnDirection, glm::vec3 rowDirection, std::vector<Segment> &segments) {
    std::vector<glm::vec3> positions;

    // TODO: parametrize tile size and spacing?
    glm::vec2 spacing(0.125, 0.2);

    for (int y = 1; y < 100; y++) {
        auto root = origin + columnDirection * spacing.y * static_cast<float>(y);
        auto intersections = geo::GetIntersections(root, rowDirection, segments);
        if (intersections.size() <= 1)
            continue;

        for (int i = 0; i < intersections.size(); i += 2) {
            float start = round(intersections[i] / spacing.x) * spacing.x;
            float end = intersections[i + 1];

            for (float x = start; x < end; x += spacing.x) {
                positions.push_back(root + rowDirection * x);
            }
        }
    }
    return positions;
}

std::vector<SceneObject> GabledRoof::GetRoofBridgeWall() {
    std::vector<Segment> leftWallEdges, rightWallEdges;
    auto ridgeWallDistances = geo::GetIntersections(_splitPoint, _ridge.GetDirection(), _perimeter);

    if (ridgeWallDistances.size() < 2)
        return {};

    for (int i = 0; i < ridgeWallDistances.size() - 1; i += 2) {
        glm::vec3 start = _splitPoint + _ridge.GetDirection() * ridgeWallDistances[i];
        glm::vec3 end = _splitPoint + _ridge.GetDirection() * ridgeWallDistances[i + 1];

        leftWallEdges.emplace_back(
            geo::RaycastPlane(start, glm::vec3(0,1,0), _leftPlane),
            geo::RaycastPlane(end, glm::vec3(0,1,0), _leftPlane)
        );

        rightWallEdges.emplace_back(
            geo::RaycastPlane(start, glm::vec3(0,1,0), _rightPlane),
            geo::RaycastPlane(end, glm::vec3(0,1,0), _rightPlane)
        );
    }
    auto mesh = geo::BridgeSegments(leftWallEdges, rightWallEdges);
    return {SceneObject(mesh, Shader::GetShaderByName("wall"))};
}

std::vector<Segment> GabledRoof::ProjectOnRoof(const std::vector<Segment> &segments) {
    std::vector<Segment> projected;
    for (const auto& segment : segments) {
        auto relativeStart = geo::Flatten(segment.Start - _ridge.Start);
        auto relativeEnd = geo::Flatten(segment.End - _ridge.End);
        auto startSide = geo::Cross(relativeStart, geo::Flatten(_ridge.GetDirection()));
        auto endSide = geo::Cross(relativeEnd, geo::Flatten(_ridge.GetDirection()));

        const auto& roofPlane = startSide + endSide < 0 ? _leftPlane : _rightPlane;
        auto startRoof = geo::RaycastPlane(segment.Start, glm::vec3(0,1,0), roofPlane);
        auto endRoof = geo::RaycastPlane(segment.End, glm::vec3(0,1,0), roofPlane);
        projected.emplace_back(startRoof, endRoof, roofPlane.normal);
    }
    return projected;
}

std::vector<SceneObject> GabledRoof::GenerateGutters(std::vector<std::vector<Segment>> segments) {
    std::vector<SceneObject> gutters;
    for (auto& segment : segments) {
        Extruder gutter(segment);
        gutter.MoveHead(glm::vec2(0.0,-RoofThickness));

        gutter.Extrude(glm::vec2(0.0,-0.01));
        gutter.Extrude(glm::vec2(-0.05,0));
        gutter.Extrude(glm::vec2(0.0,RoofThickness + 0.02));
        gutter.Extrude(glm::vec2(0.05,0));
        gutter.Extrude(glm::vec2(0.0,-0.01));

        auto drainMesh = Wall::GetMesh(gutter.GetWalls());
        gutters.emplace_back(drainMesh, Shader::GetShaderByName("basalt"));
    }

    return gutters;
}

std::vector<SceneObject> GabledRoof::GenerateRidges(const Segment &ridge, float offset) {
    auto ridgeIntersections = geo::GetIntersections(ridge.Start, ridge.GetDirection(), _overhangPerimeter);
    auto offsetIntersections = geo::GetIntersections(ridge.Start + ridge.GetTangent() * offset, ridge.GetDirection(), _overhangPerimeter);

    if (ridgeIntersections.size() != offsetIntersections.size() || ridgeIntersections.empty() || offsetIntersections.empty())
        return {};

    std::vector<SceneObject> ridges;

    for (auto i = 0; i < ridgeIntersections.size() - 1; i += 2) {
        auto ridgeStart = ridge.Start + ridge.GetDirection() * ridgeIntersections[i];
        auto offsetStart = ridge.Start + ridge.GetTangent() * offset + ridge.GetDirection() * offsetIntersections[i];

        auto ridgeEnd = ridge.Start + ridge.GetDirection() * ridgeIntersections[i + 1];
        auto offsetEnd = ridge.Start + ridge.GetTangent() * offset + ridge.GetDirection() * offsetIntersections[i + 1];


        std::vector points = {
            ridgeStart, offsetStart, offsetEnd,  ridgeEnd, ridgeStart,
        };

        if (offset > 0)
            std::reverse(points.begin(), points.end());

        auto ridgePerimeter = Segment::ToSegments(points);

        ridgePerimeter = ProjectOnRoof(ridgePerimeter);

        Extruder extruder(ridgePerimeter);
        extruder.Extrude(glm::vec2(0,RoofThickness + 0.01f));
        extruder.GetWalls();

        auto ridgeWall = Wall::GetMesh(extruder.GetWalls());
        ridges.emplace_back(ridgeWall, Shader::GetShaderByName("basalt"));

        auto ridgeMesh = geo::Fill(extruder.GetExtruderHead(), glm::vec3(0,1,0), ridge.GetDirection());
        ridges.emplace_back(ridgeMesh, Shader::GetShaderByName("basalt"));
    }

    return ridges;
}

std::vector<SceneObject> GabledRoof::GetWalls() {
    std::vector<SceneObject> walls;

    auto bisected = geo::BisectPolygon(_perimeter, _ridge).combined;
    auto projected = ProjectOnRoof(bisected);
    auto mesh = geo::BridgeSegments(projected, bisected);
    walls.emplace_back(mesh, Shader::GetShaderByName("wall"));

    walls.emplace_back(GetRoofBridgeWall());

    auto overhang = geo::Inset(projected, -Overhang);
    overhang = geo::ConnectNeighbours(overhang, true);
    auto overhangMesh = geo::BridgeSegments(projected, overhang);

    walls.emplace_back(overhangMesh, Shader::GetShaderByName("basalt"));

    return walls;
}

GabledRoof::GabledRoof() {
    LeftDescriptor = {
        .angle = 15.f,
        .minRidgeHeight = 0.f
    };
    RightDescriptor = {
        .angle = 15.f,
        .minRidgeHeight = 0.f
    };
    UpdateConfig();
}

void GabledRoof::UpdateConfig() {
    if (_perimeter.empty())
        return;

    _overhangPerimeter = geo::Inset(_perimeter, -Overhang);
    _overhangPerimeter = geo::ConnectNeighbours(_overhangPerimeter, true);

    float baseHeight = _overhangPerimeter[0].Start.y + 0.01f;

    auto ridgeRotation = glm::rotate(glm::identity<glm::mat4>(), glm::radians(RidgeAzimuth), glm::vec3(0,1,0));
    glm::vec3 splitDirection = ridgeRotation * glm::vec4(0,0,1,1);
    _splitPoint = ridgeRotation * glm::vec4(RidgeOffset,0,0,1);
    _splitPoint.y = baseHeight;
    _ridge = Segment(_splitPoint + splitDirection * 25.0f, _splitPoint - splitDirection * 25.0f);

    float leftMax = 0;
    float rightMax = 0;
    for (const auto& segment : _overhangPerimeter) {
        float distance = geo::DistanceToLine(_ridge.Start, _ridge.End, segment.Start);
        auto relative = geo::Flatten(segment.Start - _ridge.Start);
        auto left = geo::Cross(relative, geo::Flatten(_ridge.GetDirection())) < 0;
        if (left)
            leftMax = std::max(leftMax, distance);
        else
            rightMax = std::max(rightMax, distance);
    }

    float leftMinHeight = glm::max(glm::tan(glm::radians(LeftDescriptor.angle)) * leftMax, LeftDescriptor.minRidgeHeight) + baseHeight;
    float rightMinHeight = glm::max(glm::tan(glm::radians(RightDescriptor.angle)) * rightMax, RightDescriptor.minRidgeHeight) + baseHeight;

    auto leftSplitPoint = glm::vec3(_splitPoint.x, MatchLeftRightRidge ? glm::max(leftMinHeight, rightMinHeight) : leftMinHeight, _splitPoint.z);
    auto rightSplitPoint = glm::vec3(_splitPoint.x, MatchLeftRightRidge ? glm::max(leftMinHeight, rightMinHeight) : rightMinHeight, _splitPoint.z);

    _leftNormal = glm::angleAxis(glm::radians(-LeftDescriptor.angle), splitDirection) * glm::vec3(0,1,0);
    _leftTangent = glm::cross(_leftNormal, splitDirection);

    _rightNormal = glm::angleAxis(glm::radians( RightDescriptor.angle), splitDirection) * glm::vec3(0,1,0);
    _rightTangent = glm::cross(splitDirection, _rightNormal);

    _leftPlane = {leftSplitPoint, _leftNormal};
    _rightPlane = {rightSplitPoint, _rightNormal};
}

std::vector<SceneObject> GabledRoof::GetRoof() {
    auto gizmos = Gizmos::GetInstance();

    std::vector<SceneObject> roof;
    roof.emplace_back(GetWalls());

    UpdateConfig();
    auto perimeter = geo::BisectPolygon(_overhangPerimeter, _ridge);

    BisectResult projectedPerimeter = {
        .left = ProjectOnRoof(perimeter.left),
        .right = ProjectOnRoof(perimeter.right),
        .combined = ProjectOnRoof(perimeter.combined)
    };

    // Avoid z-fighting between lower overhang and roof fill
    projectedPerimeter.left = geo::Raise(projectedPerimeter.left, RoofThickness);
    projectedPerimeter.right = geo::Raise(projectedPerimeter.right, RoofThickness);
    projectedPerimeter.combined = geo::Raise(projectedPerimeter.combined, RoofThickness);


    auto leftRegions = geo::JoinIntoRegions(projectedPerimeter.left, _ridge);
    auto rightRegions = geo::JoinIntoRegions(projectedPerimeter.right, _ridge);

    // Gutters
    std::vector<std::vector<Segment>> gutterRegions;
    if (MatchLeftRightRidge) {
        gutterRegions.push_back(projectedPerimeter.combined);
    }
    else {
        gutterRegions.insert(gutterRegions.end(), leftRegions.begin(), leftRegions.end());
        gutterRegions.insert(gutterRegions.end(), rightRegions.begin(), rightRegions.end());
    }
    auto gutters = GenerateGutters(gutterRegions);
    roof.insert(roof.end(), gutters.begin(), gutters.end());

    // Ridges
    if (MatchLeftRightRidge) {
        auto width = 0.1f;
        auto leftRidge = GenerateRidges(_ridge, width);
        auto rightRidge = GenerateRidges(_ridge, -width);

        roof.insert(roof.end(), leftRidge.begin(), leftRidge.end());
        roof.insert(roof.end(), rightRidge.begin(), rightRidge.end());
    }

    // Simple roof polygon
    for (const auto& region :  leftRegions) {
        roof.emplace_back(geo::Fill(region, _leftNormal, _ridge.GetDirection()), Shader::GetShaderByName("tiles"));
    }

    for (const auto& region : rightRegions) {
        roof.emplace_back(geo::Fill(region, _rightNormal, -_ridge.GetDirection()), Shader::GetShaderByName("tiles"));
    }

    // Roof tiles
    if (HighQuality) {
        auto yawLeftTransform = glm::rotate(glm::identity<glm::mat4>(), glm::radians(RidgeAzimuth), glm::vec3(0, 1, 0));
        auto yawRightTransform = glm::rotate(glm::identity<glm::mat4>(), glm::radians(RidgeAzimuth - 180), glm::vec3(0, 1, 0));

        glm::mat4 leftRotation = glm::rotate(glm::identity<glm::mat4>(), glm::radians(LeftDescriptor.angle - 5), _ridge.GetDirection());
        glm::mat4 rightRotation = glm::rotate(glm::identity<glm::mat4>(), glm::radians(-RightDescriptor.angle + 5), _ridge.GetDirection());

        auto leftRotated = Mesh::Transform(_tile, leftRotation * yawLeftTransform);
        auto rightRotated = Mesh::Transform(_tile, rightRotation * yawRightTransform);

        // Compute roof tile positions
        std::vector<glm::vec3> leftTilePositions = FillRegions(_leftPlane.point, _leftTangent, _ridge.GetDirection(), perimeter.left);
        std::vector<glm::vec3> rightTilePosition = FillRegions(_rightPlane.point, _rightTangent, _ridge.GetDirection(), perimeter.right);

        auto leftMesh = Mesh::Stamp(leftRotated, leftTilePositions);
        auto rightMesh = Mesh::Stamp(rightRotated, rightTilePosition);
        roof.emplace_back(leftMesh, Shader::GetShaderByName("basalt"));
        roof.emplace_back(rightMesh, Shader::GetShaderByName("basalt"));
    }
    return roof;
}
