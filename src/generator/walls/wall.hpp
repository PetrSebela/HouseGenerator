#pragma once
#include <memory>

#include "mesh.hpp"
#include "segment.hpp"
#include "glm/vec3.hpp"

class Wall {
    // Segment _bottom;
    // Segment _top;

    glm::vec3 _normal;
    glm::vec3 _tangent;
    glm::vec3 _bitangent;
    glm::vec3 _origin;

    // TODO: convert wall to segment representation
    std::vector<Segment> _segments;

public:
    Wall(Segment bottom, Segment top);
    std::shared_ptr<Mesh> GetMesh();

    // Returns polygon defining the wall
    std::vector<Segment> GetSegments();

    /**
     * @param position Position on the wall relative to bottom left corner
     * @return Point in world space
     */
    glm::vec3 ToWallSpace(glm::vec2 position);

    glm::vec3 GetTangent() const {return _tangent;}
    glm::vec3 GetBitangent() const {return _bitangent;}
    glm::vec3 GetNormal() const {return _normal;}

    void AddCutout(glm::vec2 position, glm::vec2 size);
    void AddCutout(const std::vector<glm::vec2> &points);

    static std::shared_ptr<Mesh> GetMesh(std::vector<Wall> walls);
};
