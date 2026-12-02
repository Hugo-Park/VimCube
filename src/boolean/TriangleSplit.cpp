#include "TriangleSplit.h"
#include <sys/types.h>
#include "GeometryUtils.h"
#include "MeshCleanUp.h"
#include "Tolerance.h"
#include "../utility/Math.h"
#include <cstdint>
#include <array>
#include <vector>
#include <utility>

namespace vimcube::boolean
{
    namespace
    {
        /*
            Function Name : insertPoint
            Parameters : const std::vector<vimcube::geometry::Triangle>& pieces, const vimcube::geometry::Point3d& p
            Return Type : std::vector<vimcube::geometry::Triangle>
            Description : Return new list of triangles by inserting points
        */
        std::vector<vimcube::geometry::Triangle> insertPoint(const std::vector<vimcube::geometry::Triangle>& pieces, const vimcube::geometry::Point3d& p)
        {
            std::vector<vimcube::geometry::Triangle> list;

            for (const auto& t : pieces)
            {
                std::array<vimcube::geometry::Point3d, 3> pts = { t.p0, t.p1, t.p2 };

                TriangleLocationResult r = classifyPointInTriangle(p, t);
                if (r.location == TriangleLocation::EDGE)
                {
                    uint32_t i = r.index;
                    list.push_back(vimcube::geometry::Triangle(pts[i], p, pts[(i + 2) % 3]));
                    list.push_back(vimcube::geometry::Triangle(p, pts[(i + 1) % 3], pts[(i + 2) % 3]));
                }
                else if (r.location == TriangleLocation::INTERIOR)
                {
                    list.push_back(vimcube::geometry::Triangle(pts[0], pts[1], p));
                    list.push_back(vimcube::geometry::Triangle(pts[1], pts[2], p));
                    list.push_back(vimcube::geometry::Triangle(pts[2], pts[0], p));
                }
                else
                {
                    list.push_back(t);
                }
            }
            return list;
        }

        /*
            Function Name : isPointIdentical
            Parameters : const vimcube::geometry::Point3d& a, const vimcube::geometry::Point3d& b
            Return Type : bool
            Description : Check if two points are identical
        */
        bool isPointIdentical(const vimcube::geometry::Point3d& a, const vimcube::geometry::Point3d& b)
        {
            return (vimcube::math::getDistance(a, b) <= EPSILON_WELD_DISTANCE);
        }

        /*
            Function Name : isEdgeOfTriangles
            Parameters : const std::vector<vimcube::geometry::Triangle>& tList, const std::pair<vimcube::geometry::Point3d, vimcube::geometry::Point3d>& pts
            Return Type : bool
            Description : Check if point is part of the edge of triangles
        */
        bool isEdgeOfTriangles(const std::vector<vimcube::geometry::Triangle>& tList, const std::pair<vimcube::geometry::Point3d, vimcube::geometry::Point3d>& pts)
        {
            for (const auto& t : tList)
            {
                std::array<vimcube::geometry::Point3d, 3> pList = { t.p0, t.p1, t.p2 };
                for (size_t i = 0; i < 3; i++)
                {
                    if (isPointIdentical(pList[i], pts.first) && isPointIdentical(pList[(i + 2) % 3], pts.second))
                        return true;
                    if (isPointIdentical(pList[i], pts.second) && isPointIdentical(pList[(i + 2) % 3], pts.first))
                        return true;
                }
            }
            return false;
        }
    }

    /*
        Function Name : computeTriangleSplit
        Parameters : const vimcube::geometry::Triangle& t, const vimcube::geometry::Line3d& l
        Return Type : TriangleSplitResult
        Description : Split a triangle with a line
    */
    TriangleSplitResult computeTriangleSplit(const vimcube::geometry::Triangle& t, const vimcube::geometry::Line3d& l)
    {
        TriangleSplitResult result;
        if (vimcube::math::getDistance(l.start, l.end) <= EPSILON_LINE_LENGTH)
        {
            result.errorMessage = "Length of line is zero";
            return result;
        }

        std::vector<TriangleLocationResult> locationResults;
        for (const auto& p : std::array<vimcube::geometry::Point3d, 2>{l.start, l.end})
        {
            TriangleLocationResult temp = classifyPointInTriangle(p, t);
            locationResults.push_back(temp);
            if (temp.location == TriangleLocation::OUTSIDE)
            {
                if (temp.errorMessage.empty())
                {
                    result.errorMessage = "Line is outside of triangle";
                    return result;
                }
                else
                {
                    result.errorMessage = temp.errorMessage;
                    return result;
                }
            }
        }

        if (locationResults.at(0).location == TriangleLocation::VERTEX && locationResults.at(1).location == TriangleLocation::VERTEX)
        {
            result.errorMessage = "Nothing to split";
            result.tList.push_back(t);
            return result;
        }
        if (locationResults.at(0).location == TriangleLocation::EDGE && locationResults.at(1).location == TriangleLocation::EDGE)
        {
            if (locationResults.at(0).index == locationResults.at(1).index)
            {
                result.errorMessage = "Nothing to split";
                result.tList.push_back(t);
                return result;
            }
        }
        if (locationResults.at(0).location == TriangleLocation::VERTEX && locationResults.at(1).location == TriangleLocation::EDGE)
        {
            if (locationResults.at(0).index == locationResults.at(1).index)
            {
                result.errorMessage = "Nothing to split";
                result.tList.push_back(t);
                return result;
            }
            if (locationResults.at(0).index == (locationResults.at(1).index + 1) % 3)
            {
                result.errorMessage = "Nothing to split";
                result.tList.push_back(t);
                return result;
            }
        }
        if (locationResults.at(0).location == TriangleLocation::EDGE && locationResults.at(1).location == TriangleLocation::VERTEX)
        {
            if (locationResults.at(1).index == locationResults.at(0).index)
            {
                result.errorMessage = "Nothing to split";
                result.tList.push_back(t);
                return result;
            }
            if (locationResults.at(1).index == (locationResults.at(0).index + 1) % 3)
            {
                result.errorMessage = "Nothing to split";
                result.tList.push_back(t);
                return result;
            }
        }

        std::vector<vimcube::geometry::Triangle> pieces;
        pieces.push_back(t);
        pieces = insertPoint(pieces, l.start);
        pieces = insertPoint(pieces, l.end);

        result.tList = pieces;
        return result;
    }

    /*
        Function Name : computeTriangleSplit
        Parameters : const vimcube::geometry::Triangle& t, const std::vector<vimcube::geometry::Line3d>& lList
        Return Type : TriangleSplitResult
        Description : Split a triangle with multiple lines
    */
    TriangleSplitResult computeTriangleSplit(const vimcube::geometry::Triangle& t, const std::vector<vimcube::geometry::Line3d>& lList)
    {
        TriangleSplitResult result;
        std::vector<vimcube::geometry::Point3d> points;
        std::vector<vimcube::geometry::Vertex> vertices;
        std::vector<uint32_t> normalLineIndexList;
        uint32_t k = 0;
        for (const auto& l : lList)
        {
            if (vimcube::math::getDistance(l.start, l.end) <= EPSILON_LINE_LENGTH)
            {
                result.errorMessage = "Length of line is zero";
                return result;
            }

            std::vector<TriangleLocationResult> locationResults;
            for (const auto& p : std::array<vimcube::geometry::Point3d, 2>{l.start, l.end})
            {
                TriangleLocationResult temp = classifyPointInTriangle(p, t);
                locationResults.push_back(temp);
                if (temp.location == TriangleLocation::OUTSIDE)
                {
                    if (temp.errorMessage.empty())
                    {
                        result.errorMessage = "Line is outside of triangle";
                        return result;
                    }
                    else
                    {
                        result.errorMessage = temp.errorMessage;
                        return result;
                    }
                }
            }
            if (locationResults.at(0).location == TriangleLocation::VERTEX && locationResults.at(1).location == TriangleLocation::VERTEX)
            {
                points.push_back(l.start);
                points.push_back(l.end);
                k++;
                continue;
            }
            if (locationResults.at(0).location == TriangleLocation::EDGE && locationResults.at(1).location == TriangleLocation::EDGE)
            {
                if (locationResults.at(0).index == locationResults.at(1).index)
                {
                    points.push_back(l.start);
                    points.push_back(l.end);
                    k++;
                    continue;
                }
            }
            if (locationResults.at(0).location == TriangleLocation::VERTEX && locationResults.at(1).location == TriangleLocation::EDGE)
            {
                if (locationResults.at(0).index == locationResults.at(1).index)
                {
                    points.push_back(l.start);
                    points.push_back(l.end);
                    k++;
                    continue;
                }
                if (locationResults.at(0).index == (locationResults.at(1).index + 1) % 3)
                {
                    points.push_back(l.start);
                    points.push_back(l.end);
                    k++;
                    continue;
                }
            }
            if (locationResults.at(0).location == TriangleLocation::EDGE && locationResults.at(1).location == TriangleLocation::VERTEX)
            {
                if (locationResults.at(1).index == locationResults.at(0).index)
                {
                    points.push_back(l.start);
                    points.push_back(l.end);
                    k++;
                    continue;
                }
                if (locationResults.at(1).index == (locationResults.at(0).index + 1) % 3)
                {
                    points.push_back(l.start);
                    points.push_back(l.end);
                    k++;
                    continue;
                }
            }

            points.push_back(l.start);
            points.push_back(l.end);

            normalLineIndexList.push_back(k);
            k++;
        }

        vertices.push_back(t.p0);
        vertices.push_back(t.p1);
        vertices.push_back(t.p2);
        for (const auto& p : points)
        {
            vertices.push_back(vimcube::geometry::Vertex(p));
        }

        vimcube::geometry::Mesh tempMesh(vertices, std::vector<vimcube::geometry::Edge>());
        WeldResult w = weldVertices(tempMesh);
        std::vector<std::pair<uint32_t, uint32_t>> idxPairList;     // index pair only for normal lines
        for (const auto& k : normalLineIndexList)
        {
            if (w.remap[k * 2 + 3] == w.remap[k * 2 + 1 + 3]) continue;
            idxPairList.push_back({w.remap[k * 2 + 3], w.remap[k * 2 + 1 + 3]});
        }

        std::vector<vimcube::geometry::Triangle> pieces;
        pieces.push_back(t);
        for (const auto& v : w.mesh.getVertices())
        {
            pieces = insertPoint(pieces, v.position);
        }
        result.tList = pieces;
        return result;
    }
}
