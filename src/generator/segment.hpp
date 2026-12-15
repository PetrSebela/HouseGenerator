#pragma once
#include "glm/vec2.hpp"
#include "glm/vec3.hpp"
#include "glm/ext/quaternion_geometric.hpp"

/**
 * Represents building wall segment
 */
class Segment {
public:
    glm::vec3 Start;    // Segment start
    glm::vec3 End;      // Segment end
    glm::vec3 Normal = glm::vec3(0,1,0);

    Segment(glm::vec3 start, glm::vec3 end) : Start(start), End(end), Normal(glm::vec3(0,1,0)) {};
    Segment(glm::vec3 start, glm::vec3 end, glm::vec3 normal) : Start(start), End(end), Normal(normal) {};
    Segment() {};
    ~Segment() = default;

    /**
     * @return Segment length
     */
    float GetLength() const;

    /**
     * @return Segment normal on y-plane
     */
    glm::vec3 GetNormal() const;

    /**
     * @return Segment
     */
    glm::vec3 GetTangent() const;

    /**
     * @return Segment direction vector
     */
    glm::vec3 GetDirection() const;

    /**
     * @return Segment start on y-plane
     */
    glm::vec2 GetStartFlat() const;

    /**
     * @return Segment end on y-plane
     */
    glm::vec2 GetEndFlat() const;

    /**
     * @return Segment direction on y-plane
     */
    glm::vec2 GetFlatDirection() const;

    /**
     * Offsets segment along its normal
     * @param amount by which the segment is offseted
     * @return offseted segment
     */
    Segment Offset(float amount) const;


    static std::vector<Segment> ToSegments(std::vector<glm::vec3> points);
};
