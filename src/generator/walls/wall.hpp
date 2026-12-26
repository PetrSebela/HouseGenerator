#pragma once
#include <memory>

#include "mesh.hpp"
#include "segment.hpp"
#include "glm/vec3.hpp"

class Wall {
    glm::vec3 _normal;
    glm::vec3 _tangent;
    glm::vec3 _bitangent;
    glm::vec3 _origin;

    Segment _bottom;
    Segment _top;

    // TODO: convert wall to segment representation
    std::vector<Segment> _segments;
    float _width;
    float _height;
    int _id;

    std::vector<float> _space;

    inline static int INSTANCE_COUNTER = 0;

public:
    Wall(Segment bottom, Segment top);
    Wall() = default;
    ~Wall() = default;

    std::shared_ptr<Mesh> GetMesh();

    // Returns polygon defining the wall
    std::vector<Segment> GetSegments();

    /**
     * @param position Position on the wall relative to bottom left corner
     * @return Point in world space
     */
    glm::vec3 ToWallSpace(glm::vec2 position);

    std::vector<glm::vec2> GetFreeSpace();

    void TakeSpace(float from, float to);

    glm::vec3 GetTangent() const {return _tangent;}
    glm::vec3 GetBitangent() const {return _bitangent;}
    glm::vec3 GetNormal() const {return _normal;}

    float GetWidth() const {return _bottom.GetLength();}
    int GetID() const {return _id;}
    glm::vec3 GetOrigin() const {return _origin;}
    Segment GetBaseSegment() const {return _bottom;}

    void AddCutout(glm::vec2 position, glm::vec2 size);
    void AddCutout(const std::vector<glm::vec2> &points);

    static std::shared_ptr<Mesh> GetMesh(std::vector<Wall> walls);
};
