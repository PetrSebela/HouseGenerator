#include "flat_roof.hpp"
#include "flat_roof.hpp"

#include "extruder.hpp"
#include "../geometry.hpp"

std::vector<SceneObject> FlatRoof::GetRoof() {
    std::vector<SceneObject> roof;

    Extruder gutter(_perimeter);
    gutter.MoveHead(glm::vec2(0.0,-0.075));
    gutter.Extrude(glm::vec2(-0.25,0));
    gutter.Extrude(glm::vec2(0,0.125));
    gutter.Extrude(glm::vec2(0.25,0));
    gutter.Extrude(glm::vec2(0,-0.125));

    auto gutterMesh = Wall::GetMesh(gutter.GetWalls());
    roof.emplace_back(gutterMesh, Shader::GetShaderByName("basalt"));

    roof.emplace_back(geo::Fill(_perimeter, glm::vec3(0,1,0), glm::vec3(1,0,0)), Shader::GetShaderByName("tiles"));
    return roof;
}
