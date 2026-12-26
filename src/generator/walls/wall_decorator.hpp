#pragma once
#include <vector>

#include "decoration.hpp"
#include "generator.hpp"
#include "scene_object.hpp"
#include "wall.hpp"

class Generator;

class WallDecorator {
    std::vector<Wall> _walls;
    std::shared_ptr<Generator> _generator;

public:
    WallDecorator(std::shared_ptr<Generator> generator);
    WallDecorator(const WallDecorator&) = delete;
    WallDecorator& operator=(const WallDecorator&) = delete;
    
    /**
     * Registered wall for decoration process, the wall should not be used as scene object after that
     */
    void RegisterDecorated(Wall wall);

    void RegisterDecorated(const std::vector<Wall>& wall);

    /**
     * Removes all registered walls
     */
    void FlushRegistered();

    SceneObject GenerateEntrance();

    std::vector<SceneObject> DistributeEven(Decoration decoration, Wall& wall);

    std::vector<SceneObject> PlaceRandom(Decoration decoration, Wall& wall, float height);

    /**
     * @return Vector of scene objects that include walls and spawned decorated objects
     */
    std::vector<SceneObject> GetDecoratedWalls();

};
