#pragma once
#include <memory>
#include <vector>
#include <string>
#include "mesh.hpp"
#include "scene_object.hpp"
#include "segment.hpp"

enum RoofType {
    FLAT,
    GABLED,
    NONE,
};

class Roof {
protected:
    // DEPRECATED, NUKE THIS
    std::shared_ptr<Mesh> _tile = Mesh::Load("assets/models/tile_classic/tile_classic.obj");

    std::vector<Segment> _perimeter;

public:
    Roof() = default;
    virtual RoofType GetRoofType() {return NONE;}
    virtual void SetPerimeter(std::vector<Segment> perimeter);
    virtual std::vector<SceneObject> GetRoof();
};
