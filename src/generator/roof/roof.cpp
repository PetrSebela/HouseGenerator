#include "roof.hpp"

#include "geometry.hpp"
#include "scene_object.hpp"

void Roof::SetPerimeter(std::vector<Segment> perimeter) {
    _perimeter = perimeter;
}

std::vector<SceneObject> Roof::GetRoof() {
    return {};
}
