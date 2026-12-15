#include "segment.hpp"

#include "glm/glm.hpp"

float Segment::GetLength() const {
    return glm::distance(Start, End);
}

glm::vec3 Segment::GetNormal() const {
    return Normal;
}

glm::vec3 Segment::GetTangent() const {
    return glm::cross(GetNormal(), GetDirection());
}

glm::vec3 Segment::GetDirection() const{
    return glm::normalize(End - Start);
}

glm::vec2 Segment::GetStartFlat() const {
    return {Start.x, Start.z};
}

glm::vec2 Segment::GetEndFlat() const {
    return {End.x, End.z};
}

glm::vec2 Segment::GetFlatDirection() const {
    return glm::normalize(GetEndFlat() - GetStartFlat());
}

Segment Segment::Offset(float amount) const {
    glm::vec3 offset = GetNormal() * amount;
    return {Start + offset, End + offset};
}

std::vector<Segment> Segment::ToSegments(std::vector<glm::vec3> points) {
    std::vector<Segment> segments;
    for (int i = 0; i < points.size() - 1; i++)
        segments.emplace_back(points[i], points[i + 1]);
    return segments;
}
