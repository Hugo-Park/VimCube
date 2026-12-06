#ifndef GEOMETRY_UTILS_H
#define GEOMETRY_UTILS_H
#include "../geometry/GeoTypes.h"
#include "../geometry/Mesh.h"
#include <cstdint>
#include <optional>
#include <string>

namespace vimcube::boolean
{
    // Location of the point related to the plane
    enum class PlaneSide { FORWARD, BACKWARD, ON_PLANE };

    // Relation between two triangles
    // NONE : no intersection
    // SEGMENT : line of intersection exists
    // COPLANAR : on the same plane
    // INVALID : one or two triangles is degenerated
    enum class TriangleRelation { NONE, SEGMENT, COPLANAR, INVALID };

    // Relation between point and mesh
    enum class PointRelation { INSIDE, OUTSIDE, UNCERTAIN };

    // Location of target point related to triangle
    enum class TriangleLocation { VERTEX, EDGE, INTERIOR, OUTSIDE };

    struct TriangleInfo
    {
        vimcube::geometry::Vector3d normal = {0, 0, 0};
        float area = 0;
        bool isDegenerate = true;
    };

    struct TriangleIntersection
    {
        TriangleRelation relation = TriangleRelation::NONE;
        vimcube::geometry::Point3d start = {0, 0, 0};
        vimcube::geometry::Point3d end = {0, 0, 0};
    };

    struct IntersectionSegments
    {
        std::vector<std::vector<vimcube::geometry::Line3d>> linesPerFaceA;
        std::vector<std::vector<vimcube::geometry::Line3d>> linesPerFaceB;
        std::string errorMessage;
    };

    struct TriangleLocationResult
    {
        TriangleLocation location = TriangleLocation::OUTSIDE;
        uint32_t index = 0; // if EGDE, (zero position + 1) % 3 / if VERTEX, non-zero position
        std::string errorMessage;
    };

    vimcube::geometry::Triangle getTriangleFromFace(const vimcube::geometry::Mesh& m, const vimcube::geometry::Face& f);

    TriangleInfo getTriangleInfoFromPoints(const vimcube::geometry::Point3d& p1, const vimcube::geometry::Point3d& p2, const vimcube::geometry::Point3d& p3);

    float computeSignedDistance(const vimcube::geometry::Vector3d& normal, const vimcube::geometry::Point3d& point, const vimcube::geometry::Point3d& pointOnPlane);

    PlaneSide classifySignedDistance(const float d);

    vimcube::geometry::BoundingBox3d computeTriangleAABB(const vimcube::geometry::Point3d& p1, const vimcube::geometry::Point3d& p2, const vimcube::geometry::Point3d& p3);

    bool isAABBOverlap(const vimcube::geometry::BoundingBox3d& a, const vimcube::geometry::BoundingBox3d& b);

    TriangleIntersection classifyTriangleIntersection(const vimcube::geometry::Triangle& a, const vimcube::geometry::Triangle& b);

    PointRelation classifyPointRelation(const vimcube::geometry::Point3d& p, const vimcube::geometry::Mesh& m);

    IntersectionSegments computeIntersectionSegments(const vimcube::geometry::Mesh& a, const vimcube::geometry::Mesh& b);

    TriangleLocationResult classifyPointInTriangle(const vimcube::geometry::Point3d& p, const vimcube::geometry::Triangle& t);

    std::optional<uint32_t> snapPointToTriangleEdge(vimcube::geometry::Point3d& p, const vimcube::geometry::Triangle& t);
}
#endif
