#pragma once
#include <vector>

#include "roof/roof.hpp"
#include "renderer/camera.hpp"
#include "renderer/mesh.hpp"
#include "renderer/scene_object.hpp"
#include "renderer/shader.hpp"
#include "glm/glm.hpp"
#include "segment.hpp"
#include "walls/wall_decorator.hpp"

class WallDecorator;

/**
 * The house generator himself
 */
class Generator {
    std::vector<Segment> _footprint; // Base building footprint segments
    std::vector<SceneObject> _foundation;
    std::vector<SceneObject> _walls;
    std::vector<SceneObject> _roof;
    Generator() = default;

public:
    std::shared_ptr<WallDecorator> Decorator;
    std::shared_ptr<Roof> RoofGenerator;

    // Building parameters
    float Levels = 1;           // Number of stories
    float LevelHeight = 2.4f;   // Story height in meters
    float FoundationHeight = 0.4f;
    float WindowFillPercentage = 0.5;
    float AirconProbability = 0.1;
    int LevelCount = 2;
    int EntranceIndex = 0;
    int Seed = 42;

    ~Generator() = default;

    static std::shared_ptr<Generator> GetInstance();


    /**
     * Updates building footprint
     * @param footprint Building footprint
     */
    void SetFootprint(std::vector<glm::vec3> footprint);

    void SetRoofType(RoofType type);

    int GetFootprintSize() const {return _footprint.size();}

    /**
     * Regenerates building model
     */
    void RefreshModel();

    /**
     * Draws building model
     */
    void Draw();
};
