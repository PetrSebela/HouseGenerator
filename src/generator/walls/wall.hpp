#pragma once
#include <memory>

#include "mesh.hpp"
#include "segment.hpp"
#include "glm/vec3.hpp"

class Wall {
    Segment _bottom;
    Segment _top;
public:
    Wall(Segment bottom, Segment top) : _bottom(bottom), _top(top) {};
    std::shared_ptr<Mesh> GetMesh();
    static std::shared_ptr<Mesh> GetMesh(std::vector<Wall> walls);
};
