#include "wall.hpp"

#include "geometry.hpp"

std::shared_ptr<Mesh> Wall::GetMesh() {




    auto wallTangent = _bottom.GetDirection();
    auto wallNormal = glm::cross(wallTangent, glm::normalize(_top.Start - _bottom.Start));
    return geo::Fill(Segment::ToSegments({_bottom.Start, _bottom.End, _top.End, _top.Start, _bottom.Start}), wallNormal, wallTangent);

    std::vector<GLuint> indices {0,1,2,1,2,3};

    // auto wallTangent = _bottom.GetDirection();
    // auto wallNormal = glm::cross(wallTangent, glm::normalize(_top.Start - _bottom.Start));

    float wallHeight = glm::distance(_bottom.Start, _top.Start);
    float wallWidth = _bottom.GetLength();
    float baseHeight = _bottom.Start.y;


    std::vector<Vertex> vertices {
    {
            .position = _bottom.Start,
            .normal = wallNormal,
            .tangent = wallTangent,
            .UV = glm::vec2(0, baseHeight),
        },
    {
            .position = _bottom.End,
            .normal = wallNormal,
            .tangent = wallTangent,
            .UV = glm::vec2(wallWidth, baseHeight),
        },
    {
            .position = _top.Start,
            .normal = wallNormal,
            .tangent = wallTangent,
            .UV = glm::vec2(0, baseHeight + wallHeight),
        },
    {
            .position = _top.End,
            .normal = wallNormal,
            .tangent = wallTangent,
            .UV = glm::vec2(wallWidth, baseHeight + wallHeight),
        }
    };

    return std::make_shared<Mesh>(vertices, indices);
}

std::shared_ptr<Mesh> Wall::GetMesh(std::vector<Wall> walls) {
    std::shared_ptr<Mesh> mesh = std::make_shared<Mesh>();
    for (auto& wall : walls) {
        mesh->Join(wall.GetMesh());
    }
    return mesh;
}
