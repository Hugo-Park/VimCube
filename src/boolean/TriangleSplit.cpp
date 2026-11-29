#include "TriangleSplit.h"
#include "GeometryUtils.h"
#include "Tolerance.h"
#include "../utility/Math.h"
#include <cstdint>
#include <array>

namespace vimcube::boolean
{
    namespace
    {
        /*
            Function Name : insertPoint
            Parameters : const std::vector<vimcube::geometry::Triangle>& pieces, const vimcube::geometry::Point3d& p
            Return Type : std::vector<vimcube::geometry::Triangle>
            Description : Retern new list of triangles by inserting points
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
            return result;
        }
        if (locationResults.at(0).location == TriangleLocation::EDGE && locationResults.at(1).location == TriangleLocation::EDGE)
        {
            if (locationResults.at(0).index == locationResults.at(1).index)
            {
                result.errorMessage = "Nothing to split";
                return result;
            }
        }
        if (locationResults.at(0).location == TriangleLocation::VERTEX && locationResults.at(1).location == TriangleLocation::EDGE)
        {
            if (locationResults.at(0).index == locationResults.at(1).index)
            {
                result.errorMessage = "Nothing to split";
                return result;
            }
            if (locationResults.at(0).index == (locationResults.at(1).index + 1) % 3)
            {
                result.errorMessage = "Nothing to split";
                return result;
            }
        }
        if (locationResults.at(0).location == TriangleLocation::EDGE && locationResults.at(1).location == TriangleLocation::VERTEX)
        {
            if (locationResults.at(1).index == locationResults.at(0).index)
            {
                result.errorMessage = "Nothing to split";
                return result;
            }
            if (locationResults.at(1).index == (locationResults.at(0).index + 1) % 3)
            {
                result.errorMessage = "Nothing to split";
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
}
