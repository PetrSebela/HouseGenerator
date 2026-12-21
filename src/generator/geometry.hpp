#pragma once
#include "renderer/mesh.hpp"
#include "glm/glm.hpp"
#include "segment.hpp"
#include "walls/wall.hpp"
#include "renderer/vertex.hpp"

// TODO: make this module more explicit around in what space are the operation performed (2D, 3D)

// Collection of function for manipulating geometry (basically blender operations)
struct Plane {
    glm::vec3 point;
    glm::vec3 normal;
};

struct BisectResult {
    std::vector<Segment> left;      // Segments on the left side of the bisector
    std::vector<Segment> right;     // Segments on the right side of the bisector
    std::vector<Segment> combined;  // Segments in original order but with bisected segments
};

struct IntersectResult {
    float leftDistance = 0;                 // Multiple of left segment direction
    float rightDistance = 0;                // Multiple of right segment direction
    bool parallel = false;                  // True if intersected segments are parallel
    glm::vec2 point = glm::vec2(0);         // Flat intersection point (projected onto y plane)

    bool hasFallback = false;               // ONLY FOR 3D: If possible fallback was found
    glm::vec3 fallback = glm::vec3(0);      // This point is calculated only for 3D segments
};

namespace geo {
    /**
     * @return Closes point on line defined by points a and b from point
     */
    glm::vec3 ClosestPointOnLine(glm::vec3 a, glm::vec3 b, glm::vec3 point);

    /**
     * @return Distance to closes point on line (a - b) from point
     */
    float DistanceToLine(glm::vec3 a, glm::vec3 b, glm::vec3 point);
    /**
     * Point at which two line intersect
     */
    IntersectResult Intersection(glm::vec2 a, glm::vec2 adx, glm::vec2 b, glm::vec2 bdx);

    /**
    * Point at which two line intersect
    */
    IntersectResult Intersection(Segment a, Segment b);

    bool SegmentsIntersect(Segment a, Segment b);



    /**
     * Intersection point between ray and plane
     * @param point ray origin point
     * @param direction ray direction
     * @param plane
     * @return intersection point
     */
    glm::vec3 RaycastPlane(glm::vec3 point, glm::vec3 direction, Plane plane);

    /**
     * Moves segments on y axis by amount
     */
    std::vector<Segment> Raise(std::vector<Segment> &segments, float amount);

    /**
     * Insets each segment by its right normal on y plane
     */
    std::vector<Segment> Inset(std::vector<Segment>& segments, float amount);

    /**
     * Connects neighbouring edges
     * @param segments vector of segments
     * @param loop if first and last segments should be connected
     * @return vector of connected segments
     */
    std::vector<Segment> ConnectNeighbours(std::vector<Segment>& segments, bool loop);

    /**
     * Creates mesh that bridges two segment paths
     */
    std::shared_ptr<Mesh> BridgeSegments(std::vector<Segment>& a, std::vector<Segment>& b);

    /**
     * @return True if more area of provided segment is on the right side of the split line
     */
    bool GetSegmentSide(const Segment &segment, const Segment &bisector);

    /**
     * Triangulates polygon defined by vector of segments
     * Based on https://alienryderflex.com/triangulation
     * @param outline polygon outlines defined by vector of neighbouring segments
     * @param normal
     * @param tangent
     * @return pointer to mesh object
     */
    std::shared_ptr<Mesh> Fill(std::vector<Segment> outline, glm::vec3 normal, glm::vec3 tangent);

    bool IsClockwise(glm::vec3 a, glm::vec3 b, glm::vec3 c);

    bool IsInsideTriangle(glm::vec2 a, glm::vec2 b, glm::vec2 c, glm::vec2 point);

    float Cross(glm::vec2 a, glm::vec2 b);

    glm::vec2 Flatten(glm::vec3 a);

    float Distance(glm::vec3 a, Plane plane);

    std::vector<float> GetIntersections(glm::vec3 point, glm::vec3 direction, std::vector<Segment>& segments);

    BisectResult BisectPolygon(const std::vector<Segment> &segments, Segment& bisector);

    std::vector<std::vector<Segment>> JoinIntoRegions(const std::vector<Segment> &segments, Segment bisector);

    /**
     * Returns angle between two vectors in degrees
     */
    float Angle(glm::vec3 a, glm::vec3 b);
}
