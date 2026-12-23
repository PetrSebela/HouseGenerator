#include "generator.hpp"

#include <iostream>

#include "extruder.hpp"
#include "renderer/camera.hpp"
#include "geometry.hpp"
#include "random.hpp"
#include "roof/roof.hpp"
#include "roof/flat_roof.hpp"
#include "renderer/texture.hpp"
#include "roof/gabled_roof.hpp"
#include "roof/hipped_roof.hpp"

Generator::Generator() {
    Decorator = std::make_shared<WallDecorator>();
    RoofGenerator = std::make_shared<Roof>();
    RoofGenerator = std::make_shared<GabledRoof>();
}


void Generator::SetFootprint(std::vector<glm::vec3> footprint) {
    _footprint.clear();

    for (int i = 0; i < footprint.size(); i++) {
        Segment segment(footprint[i], footprint[(i + 1) % footprint.size()]);
        _footprint.push_back(segment);
    }
}

void Generator::UpdateConfig() {
    Decorator->EntranceDirection = EntranceDirection;
}

void Generator::RefreshModel() {
    Random::Init(42);

    _foundation.clear();

    Extruder foundation(_footprint);
    foundation.MoveHead(glm::vec2(0.25,0.0));
    foundation.Extrude(glm::vec2(0, FoundationHeight));
    _foundation.emplace_back(Wall::GetMesh(foundation.GetWalls()), Shader::GetShaderByName("foundation"));

    auto insulationBase = foundation.GetExtruderHead();
    Extruder insulation(insulationBase);
    insulation.Extrude(glm::vec2(-0.025,0));
    insulation.Extrude(glm::vec2(0.0, 0.025));
    insulation.Extrude(glm::vec2(0.025, 0.0));
    insulation.Extrude(glm::vec2(0.0, 0.01));
    insulation.Extrude(glm::vec2(-0.025, 0.0));
    _foundation.emplace_back(Wall::GetMesh(insulation.GetWalls()), Shader::GetShaderByName("basalt"));

    auto wallBase = insulation.GetExtruderHead();
    Extruder wall(wallBase);
    wall.Extrude(glm::vec2(0, LevelHeight));
    wall.Extrude(glm::vec2(0, LevelHeight));

    auto roofPerimeter = wall.GetExtruderHead();
    RoofGenerator->SetPerimeter(roofPerimeter);
    _roof = RoofGenerator->GetRoof();

    Decorator->FlushRegistered();
    Decorator->RegisterDecorated(wall.GetWalls());
    _walls = Decorator->GetDecoratedWalls();
}

void Generator::Draw() {
    for (auto& part: _foundation)
        part.Draw();

    for (auto& part: _walls)
        part.Draw();

    for (auto& part: _roof)
        part.Draw();
}
