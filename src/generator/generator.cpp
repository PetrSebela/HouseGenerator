#include "generator.hpp"

#include <iostream>

#include "extruder.hpp"
#include "renderer/camera.hpp"
#include "geometry.hpp"
#include "roof/roof.hpp"
#include "roof/flat_roof.hpp"
#include "renderer/texture.hpp"
#include "roof/gabled_roof.hpp"
#include "roof/hipped_roof.hpp"

Generator::Generator() {
    Decorator = std::make_shared<WallDecorator>();
    RoofGenerator = std::make_shared<Roof>();
    auto foundationShader = Shader::GetShaderByName("foundation");
    _foundation->SetShader(foundationShader);
    RoofGenerator = std::make_shared<GabledRoof>();
}

void Generator::SetFootprint(std::vector<glm::vec3> footprint) {
    _footprint.clear();

    for (int i = 0; i < footprint.size(); i++) {
        Segment segment(footprint[i], footprint[(i + 1) % footprint.size()]);
        _footprint.push_back(segment);
    }
}

void Generator::RefreshModel() {
    Extruder foundation(_footprint);
    foundation.Extrude(glm::vec2(0, FoundationHeight));
    foundation.Extrude(glm::vec2(0.2, 0));
    foundation.Extrude(glm::vec2(0, -FoundationHeight));

    _foundation->SetMesh(Wall::GetMesh(foundation.GetWalls()));

    Extruder wall(_footprint);
    wall.MoveHead(glm::vec2(0.1, FoundationHeight));
    // for (auto i = 0; i < 4; i++)
    wall.Extrude(glm::vec2(0, LevelHeight));

    auto roofPerimeter = wall.GetExtruderHead();
    RoofGenerator->SetPerimeter(roofPerimeter);
    _roof = RoofGenerator->GetRoof();

    Decorator->FlushRegistered();
    Decorator->RegisterDecorated(wall.GetWalls());
    _walls = Decorator->GetDecoratedWalls();
}

void Generator::Draw() {
    _foundation->Draw();

    for (auto& part: _walls)
        part.Draw();

    for (auto& part: _roof)
        part.Draw();
}
