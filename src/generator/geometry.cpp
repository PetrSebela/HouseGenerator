#include "geometry.hpp"

#include <algorithm>
#include <iostream>
#include <ostream>
#include <stack>
#include <stdexcept>

#include "gizmos.hpp"
#include "renderer/line.hpp"
#include "roof/gabled_roof.hpp"

glm::vec3 geo::ClosestPointOnLine(glm::vec3 a, glm::vec3 b, glm::vec3 point) {
    auto segmentLength = distance(a, b);
    auto cursorVector = point - a;
    auto lineVector = (b - a) / segmentLength;
    float distance = glm::dot(cursorVector, lineVector);
    if (distance <= 0)
        return a;
    if (distance >= segmentLength)
        return b;

    return a + lineVector * distance;
}

float geo::DistanceToLine(glm::vec3 a, glm::vec3 b, glm::vec3 point) {
    auto closest = ClosestPointOnLine(a, b, point);
    return glm::distance(closest, point);
}

IntersectResult geo::Intersection(glm::vec2 a, glm::vec2 adx, glm::vec2 b, glm::vec2 bdx) {
    IntersectResult result{
        std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::quiet_NaN(),
        true,
        glm::vec2(std::numeric_limits<float>::quiet_NaN()),
    };

    float cross = adx.x * bdx.y - adx.y * bdx.x;

    if (std::abs(cross) <= 1e-3f * glm::length(adx) * glm::length(bdx))
        return result;

    glm::vec2 diff = b - a;
    result.leftDistance = (diff.x * bdx.y - diff.y * bdx.x) / cross;
    result.rightDistance = (diff.x * adx.y - diff.y * adx.x) / cross;
    result.point = a + adx * result.leftDistance;
    result.parallel = false;
    return result;
}

IntersectResult geo::Intersection(Segment a, Segment b) {
    auto result = Intersection(
        a.GetStartFlat(),
        a.GetFlatDirection(),
        b.GetStartFlat(),
        b.GetFlatDirection()
    );

    if (!result.parallel)
        return result;

    // I am not proud of how this architecture works
    // It is very very very convoluted, but at this point this module has so much caveats
    // so that i would like to rewrite all of it into 3D, but there is not much time left before submission.
    // I will rewrite it later, i promise :)
    auto plane = glm::cross(a.GetDirection(), b.GetDirection());
    auto bitangent = glm::cross(a.GetDirection(), plane);

    auto correction = glm::inverse(glm::mat3(
        bitangent,
        plane,
        glm::normalize(a.GetDirection())
    ));

    auto correctedResult = Intersection(
        Flatten( correction * a.Start),
        Flatten( correction * a.GetDirection()),
        Flatten( correction * b.Start),
        Flatten( correction * b.GetDirection())
    );

    // Allow fallback only if directions do not match
    result.hasFallback = glm::abs(glm::dot(a.GetDirection(), b.GetDirection())) < 0.99f;
    result.fallback = a.Start + a.GetDirection() * correctedResult.leftDistance;
    return result;
}

bool geo::SegmentsIntersect(Segment a, Segment b) {
    auto intersection = Intersection(a, b);
    return intersection.leftDistance >= 0 && intersection.leftDistance <= a.GetLength() && intersection.rightDistance >= 0 && intersection.rightDistance < b.GetLength();
}

std::vector<Segment> geo::Raise(std::vector<Segment> &segments, float amount) {
    std::vector<Segment> offseted;
    for (auto segment: segments) {
        offseted.emplace_back(segment.Start + glm::vec3(0, amount, 0), segment.End + glm::vec3(0, amount, 0), segment.Normal);
    }
    return offseted;
}

std::vector<Segment> geo::Inset(std::vector<Segment> &segments, float amount) {
    std::vector<Segment> offseted;
    for (auto &segment: segments) {
        auto direction = segment.GetTangent();
        offseted.emplace_back(segment.Start + direction * amount, segment.End + direction * amount, segment.Normal);
    }
    return offseted;
}

std::vector<Segment> geo::ConnectNeighbours(std::vector<Segment> &segments, bool loop) {
    std::vector<Segment> connected;
    for (int i = 0; i < segments.size(); i++) {
        auto current = segments[i];
        auto before = Intersection(current, segments[(i + segments.size() - 1) % segments.size()]);
        auto after = Intersection(current, segments[(i + 1) % segments.size()]);

        float flatDistance = glm::length(current.GetEndFlat() - current.GetStartFlat());
        float slope   = flatDistance > 1e-6f ? (current.End.y - current.Start.y) / flatDistance : 0.0f;
        float leftHeight  = current.Start.y + slope * (before.parallel ? 0 : before.leftDistance);
        float rightHeight = current.Start.y + slope * (after.parallel ? flatDistance : after.leftDistance);

        auto left = before.parallel ? (before.hasFallback ? before.fallback : current.Start) : glm::vec3(before.point.x, leftHeight, before.point.y);
        auto right = after.parallel ? (after.hasFallback ? after.fallback : current.End) : glm::vec3(after.point.x, rightHeight, after.point.y);

        connected.emplace_back(left, right, current.Normal);
    }

    return connected;
}

std::shared_ptr<Mesh> geo::BridgeSegments(std::vector<Segment> &a, std::vector<Segment> &b) {
    if (a.size() != b.size())
         throw std::invalid_argument("Bridge operation requires same amount of segments on each side");

    std::vector<Vertex> vertices;
    std::vector<GLuint> indices;

    for (int i = 0; i < a.size(); i++) {
        auto left = a[i];
        auto right = b[i];

        glm::vec3 normal = glm::cross(left.GetDirection(), glm::normalize(left.Start - right.Start));

        vertices.push_back({
            .position = left.Start,
            .normal = normal,
            .tangent = left.GetDirection(),
            .UV = glm::vec2(0, 0)
        });
        vertices.push_back({
            .position = left.End,
            .normal = normal,
            .tangent = left.GetDirection(),
            .UV = glm::vec2(left.GetLength(), 0)
        });
        vertices.push_back({
            .position = right.Start,
            .normal = normal,
            .tangent = left.GetDirection(),
            .UV = glm::vec2(0, glm::distance(left.Start, right.Start))
        });
        vertices.push_back({
            .position = right.End,
            .normal = normal,
            .tangent = left.GetDirection(),
            .UV = glm::vec2(right.GetLength(), glm::distance(left.End, right.End))
        });

        int base = i * 4;
        indices.push_back(base + 0);
        indices.push_back(base + 1);
        indices.push_back(base + 2);
        indices.push_back(base + 2);
        indices.push_back(base + 1);
        indices.push_back(base + 3);
    }

    return std::make_shared<Mesh>(vertices, indices);
}

bool geo::GetSegmentSide(const Segment& segment, const  Segment& bisector) {
    auto relativeStart = geo::Flatten(segment.Start - bisector.Start);
    auto relativeEnd = geo::Flatten(segment.End - bisector.End);
    auto startCross = geo::Cross(relativeStart, geo::Flatten(bisector.GetDirection()));
    auto endCross = geo::Cross(relativeEnd, geo::Flatten(bisector.GetDirection()));
    return startCross + endCross > 0;
}

std::shared_ptr<Mesh> geo::Fill(std::vector<Segment> outline, glm::vec3 normal, glm::vec3 tangent) {
    if (outline.size() <= 2)
        return std::make_shared<Mesh>();

    auto bitangent = glm::cross(tangent, normal);
    auto correctionMatrix = glm::inverse(glm::mat3(
        tangent,
        normal,
        bitangent
        ));
    auto gizmos = Gizmos::GetInstance();

    std::vector<Vertex> vertices;
    std::vector<GLuint> indices;

    std::vector<glm::vec3> points;
    for (const auto& point: outline) {
        points.push_back(point.Start);
    }

    int offset = 0;
    while (points.size() >= 3 && offset < points.size()) {
        auto start = points[offset];
        auto middle = points[(offset + 1) % points.size()];
        auto end = points[(offset + 2) % points.size()];

        auto startCorrected = correctionMatrix * start;
        auto middleCorrected = correctionMatrix * middle;
        auto endCorrected = correctionMatrix * end;

        if (!IsClockwise(startCorrected, middleCorrected, endCorrected)) {
            offset++;
            continue;
        }

        bool invalid = false;

        for (auto point : points) {
            if (point == start || point == middle || point == end)
                continue;

            invalid |= IsInsideTriangle(
                Flatten(startCorrected),
                Flatten(middleCorrected),
                Flatten(endCorrected),
                Flatten(correctionMatrix * point)
            );
        }

        if (invalid) {
            offset++;
            continue;
        }

        points.erase(points.begin() + (offset + 1) % points.size());
        offset = 0;

        indices.push_back(vertices.size());
        indices.push_back(vertices.size() + 1);
        indices.push_back(vertices.size() + 2);

        vertices.push_back({start, glm::vec3(0), normal, tangent,Flatten(startCorrected)});
        vertices.push_back({middle, glm::vec3(0), normal, tangent, Flatten(middleCorrected)});
        vertices.push_back({end, glm::vec3(0), normal, tangent, Flatten(endCorrected)});
    }
    return std::make_shared<Mesh>(vertices, indices);
}

bool geo::IsClockwise(glm::vec3 a, glm::vec3 b, glm::vec3 c) {
    auto ab = b - a;
    auto ac = c - a;
    auto normal = glm::cross(ac, ab);
    return glm::dot(normal, glm::vec3(0,1.0f,0)) < 0;
}

float geo::Cross(glm::vec2 a, glm::vec2 b) {
    return a.x * b.y - a.y * b.x;
}

glm::vec2 geo::Flatten(glm::vec3 a) {
    return glm::vec2(a.x, a.z);
}

float geo::Distance(glm::vec3 a, Plane plane) {
    return glm::dot(a - plane.point, glm::normalize(plane.normal));
}

glm::vec3 geo::RaycastPlane(glm::vec3 point, glm::vec3 direction, Plane plane) {
    const float denom = glm::dot(plane.normal, direction);

    if (glm::abs(denom) < 1e-8f)
        return glm::vec3(std::numeric_limits<float>::quiet_NaN());

    const float t = glm::dot(plane.point - point, plane.normal) / denom;

    if (t < 0.0f)
        return glm::vec3(std::numeric_limits<float>::quiet_NaN());

    return point + t * direction;
}

std::vector<float> geo::GetIntersections(glm::vec3 point, glm::vec3 direction, std::vector<Segment>& segments) {
    auto flatPoint = Flatten(point);
    auto flatDirection = Flatten(direction);
    std::vector<float> intersections;

    for (const auto& segment : segments) {
        auto distances = Intersection(flatPoint, flatDirection, segment.GetStartFlat(), segment.GetFlatDirection());
        if (distances.parallel || distances.rightDistance < 0 || distances.rightDistance > segment.GetLength())
            continue;
        intersections.push_back(distances.leftDistance);
    }

    std::sort(intersections.begin(), intersections.end());
    return intersections;
}

BisectResult geo::BisectPolygon(const std::vector<Segment> &segments, Segment& bisector) {
    std::vector<Segment> leftSide;
    std::vector<Segment> rightSide;
    std::vector<Segment> merged;

    for (const auto & segment : segments) {
        auto relativeStart = geo::Flatten(segment.Start - bisector.Start);
        auto relativeEnd = geo::Flatten(segment.End - bisector.End);

        auto startCross = geo::Cross(relativeStart, geo::Flatten(bisector.GetDirection()));
        auto endCross = geo::Cross(relativeEnd, geo::Flatten(bisector.GetDirection()));

        bool onBisector = glm::abs(startCross) < 1e-3 || glm::abs(endCross) < 1e-3;
        if (onBisector) {
            if (glm::sign(startCross + endCross) < 0)
                leftSide.push_back(segment);
            else
                rightSide.push_back(segment);
            merged.push_back(segment);
            continue;
        }

        bool sameSide = glm::sign(startCross) == glm::sign(endCross);
        if (sameSide) {
            if (glm::sign(startCross) < 0)
                leftSide.push_back(segment);
            else
                rightSide.push_back(segment);
            merged.push_back(segment);
            continue;
        }


        auto result = Intersection(bisector, segment);
        Segment leftHalf(segment.Start, glm::vec3(result.point.x, segment.Start.y,result.point.y));
        Segment rightHalf(glm::vec3(result.point.x, segment.Start.y,result.point.y), segment.End);
        merged.push_back(leftHalf);
        merged.push_back(rightHalf);

        if (glm::sign(startCross) < 0) {
            leftSide.push_back(leftHalf);
            rightSide.push_back(rightHalf);
        }
        else {
            leftSide.push_back(rightHalf);
            rightSide.push_back(leftHalf);
        }
    }

    return {leftSide, rightSide, merged};
}


std::vector<std::vector<Segment>> geo::JoinIntoRegions(const std::vector<Segment> &segments, Segment bisector) {
    bool loop = true;
    for (int i = 0; i < segments.size(); ++i) {
        loop &= glm::distance(segments[i].GetEndFlat(), segments[(i + 1)%segments.size()].GetStartFlat()) < 1e-3f;
    }

    if (loop)
        return {segments};

    int left = 0;
    for (const auto& segment : segments) {
        left += GetSegmentSide(segment, bisector) ? 1 : -1;
    }

    glm::vec3 axis = bisector.GetDirection() * (left < 0 ? 1.0f : -1.0f);

    int startSegmentIndex = 0;
    for (int i = 0; i < segments.size(); ++i) {
        if (glm::distance(segments[i].End, segments[(i + 1) % segments.size()].Start) > 1e-3) {
            startSegmentIndex = i + 1;
            break;
        }
    }

    std::vector<std::vector<Segment>> chains;
    std::vector<Segment> chain;
    for (size_t i = 0; i < segments.size(); ++i) {
        auto current  = segments[(startSegmentIndex + i) % segments.size()];
        auto next = segments[(startSegmentIndex + i + 1) % segments.size()];

        chain.push_back(current);
        if (glm::distance(current.End, next.Start) > 1e-3) {
            chains.push_back(chain);
            chain.clear();
        }
    }

    if (!chain.empty())
        chains.push_back(chain);

    struct Span {
        float start;
        float end;
        std::vector<Segment> segments;
    };

    std::vector<Span> outerSpans;
    std::vector<Span> innerSpans;

    for (auto continuous : chains) {
        auto start = continuous.front().Start - bisector.Start;
        auto end = continuous.back().End - bisector.Start;

        auto startDistance = glm::dot(start, axis);
        auto endDistance = glm::dot(end, axis);

        auto& span = startDistance < endDistance ? outerSpans : innerSpans;
        span.push_back({
            startDistance,
            endDistance,
            continuous
        });
    }

    sort(outerSpans.begin(), outerSpans.end(), [](const Span& a, const Span& b){return a.start < b.start;});
    sort(innerSpans.begin(), innerSpans.end(), [](const Span& a, const Span& b){return a.start > b.start;});

    std::vector<std::vector<Segment>> weaved;
    for (const auto& span : outerSpans) {
        std::vector<Segment> weave = span.segments;

        for (const auto& inner : innerSpans) {
            if (span.start < inner.end && span.end > inner.start) {
                weave.emplace_back(weave.back().End, inner.segments.front().Start);
                weave.insert(weave.end(), inner.segments.begin(), inner.segments.end());
            }
        }

        weave.emplace_back(
            weave.back().End,
            weave.front().Start,
            weave.front().Normal
        );
        weaved.push_back(weave);
    }

    return weaved;
}

float geo::Angle(glm::vec3 a, glm::vec3 b) {
    return glm::acos(glm::dot(glm::normalize(a), glm::normalize(b))) * 180.0f / glm::pi<float>();
}

bool geo::IsInsideTriangle(glm::vec2 a, glm::vec2 b, glm::vec2 c, glm::vec2 point) {
    float d1 = Cross(b - a, point - a);
    float d2 = Cross(c - b, point - b);
    float d3 = Cross(a - c, point - c);
    return (d1 <= 0 && d2 <= 0 && d3 <= 0) || (d1 >= 0 && d2 >= 0 && d3 >= 0);
}
