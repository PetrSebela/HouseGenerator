#pragma once
#include "roof.hpp"


class FlatRoof : public Roof {

public:
    FlatRoof() = default;
    RoofType GetRoofType() override {return FLAT;}
    std::vector<SceneObject> GetRoof() override;
};
