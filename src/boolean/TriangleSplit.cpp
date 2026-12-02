#include "TriangleSplit.h"
#include <sys/types.h>
#include "GeometryUtils.h"
#include "MeshCleanUp.h"
#include "Tolerance.h"
#include "../utility/Math.h"
#include <cstdint>
#include <array>
#include <limits>
#include <vector>
#include <utility>
#include <optional>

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

        /*
            Function Name : getIdenticalVertexIndex
            Parameters : const vimcube::geometry::Point3d& p, const std::vector<vimcube::geometry::Vertex>& vList
            Return Type : uint32_t
            Description : Get vertex index identical with target point(return uint32_t::max() if not found)
        */
        uint32_t getIdenticalVertexIndex(const vimcube::geometry::Point3d& p, const std::vector<vimcube::geometry::Vertex>& vList)
        {
            float bestDist = std::numeric_limits<float>::max();
            vimcube::geometry::Vertex bestVertex({std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()});
            size_t bestIdx = 0;

            size_t i = 0;
            for (const auto& v : vList)
            {
                float dist = vimcube::math::getDistance(p, v.position);
                if (dist < bestDist)
                {
                    bestDist = dist;
                    bestVertex = v;
                    bestIdx = i;
                }
                i++;
            }
            if (bestVertex.position.x == std::numeric_limits<float>::max())
            {
                return std::numeric_limits<uint32_t>::max();
            }
            if (bestDist > EPSILON_WELD_DISTANCE)
            {
                return std::numeric_limits<uint32_t>::max();
            }
            return bestIdx;
        }

        /*
            Function Name : convertTrianglesToFaces
            Parameters : const std::vector<vimcube::geometry::Triangle>& tList, const std::vector<vimcube::geometry::Vertex>& vList
            Return Type : std::optional<std::vector<vimcube::geometry::Face>>
            Description : Convert triangles to faces
        */
        std::optional<std::vector<vimcube::geometry::Face>> convertTrianglesToFaces(const std::vector<vimcube::geometry::Triangle>& tList, const std::vector<vimcube::geometry::Vertex>& vList)
        {
            std::vector<vimcube::geometry::Face> faces;
            for (const auto& t : tList)
            {
                std::array<uint32_t, 3> idxList;
                size_t i = 0;
                for (const auto& p : std::array<vimcube::geometry::Point3d, 3>{t.p0, t.p1, t.p2})
                {
                    idxList[i] = getIdenticalVertexIndex(p, vList);
                    if (idxList[i] == std::numeric_limits<uint32_t>::max())
                    {
                        return std::nullopt;
                    }
                    i++;
                }
                faces.push_back(vimcube::geometry::Face(idxList[0], idxList[1], idxList[2]));
            }
            return faces;
        }

        /*
            Function Name : orient
            Parameters : const vimcube::geometry::Point3d& a, const vimcube::geometry::Point3d& b, const vimcube::geometry::Point3d& c, const vimcube::geometry::Vector3d& normal
            Return Type : float
            Description : Check crossing
        */
        float orient(const vimcube::geometry::Point3d& a, const vimcube::geometry::Point3d& b, const vimcube::geometry::Point3d& c, const vimcube::geometry::Vector3d& normal)
        {
            // ((b-a) x (c-a)) \dot n
            return vimcube::math::dotProductVector3d(vimcube::math::crossProductVector3d(vimcube::math::subtractVector3d(vimcube::math::castToVector3d(b), vimcube::math::castToVector3d(a)), vimcube::math::subtractVector3d(vimcube::math::castToVector3d(c), vimcube::math::castToVector3d(a))), normal);
        }

        /*
            Function Name : computeCrossingEdges
            Parameters : const std::vector<vimcube::geometry::Face>& fList, const std::vector<vimcube::geometry::Vertex>& vList, const std::pair<uint32_t, uint32_t>& lineIdx, const vimcube::geometry::Vector3d& planeNormal
            Return Type : std::vector<std::pair<uint32_t, uint32_t>>
            Description : Get crossing edges
        */
        std::vector<std::pair<uint32_t, uint32_t>> computeCrossingEdges(const std::vector<vimcube::geometry::Face>& fList, const std::vector<vimcube::geometry::Vertex>& vList, const std::pair<uint32_t, uint32_t>& lineIdx, const vimcube::geometry::Vector3d& planeNormal)
        {
            std::vector<std::pair<uint32_t, uint32_t>> result;
            std::set<std::pair<uint32_t, uint32_t>> edgeSet;

            // construct set of edges
            for (const auto& f : fList)
            {
                if (f.v0 > f.v1) edgeSet.insert({f.v1, f.v0});
                else edgeSet.insert({f.v0, f.v1});

                if (f.v1 > f.v2) edgeSet.insert({f.v2, f.v1});
                else edgeSet.insert({f.v1, f.v2});

                if (f.v2 > f.v0) edgeSet.insert({f.v0, f.v2});
                else edgeSet.insert({f.v2, f.v0});
            }

            // excute crossing test
            for (const auto& s : edgeSet)
            {
                if (s.first == lineIdx.first || s.first == lineIdx.second || s.second == lineIdx.first || s.second == lineIdx.second) continue;
                float test1 = orient(vList[lineIdx.first].position, vList[lineIdx.second].position, vList[s.first].position, planeNormal);
                float test2 = orient(vList[lineIdx.first].position, vList[lineIdx.second].position, vList[s.second].position, planeNormal);
                if (test1 * test2 >= 0) continue;

                float test3 = orient(vList[s.first].position, vList[s.second].position, vList[lineIdx.first].position, planeNormal);
                float test4 = orient(vList[s.first].position, vList[s.second].position, vList[lineIdx.second].position, planeNormal);

                if (test3 * test4 < 0)
                {
                    result.push_back({s.first, s.second});
                }
            }
            return result;
        }

        /*
            Function Name : checkDirection
            Parameters : const vimcube::geometry::Face& f, uint32_t u, uint32_t v
            Return Type : bool
            Description : Check winding direction: if u->v return true, if v->u return false
        */
        bool checkDirection(const vimcube::geometry::Face& f, uint32_t u, uint32_t v)
        {
            uint32_t uPos = 0;
            std::array<uint32_t, 3> vList = {f.v0, f.v1, f.v2};
            for (const auto& vIdx : vList)
            {
                if (u == vIdx)
                {
                    break;
                }
                uPos++;
            }
            if (v == vList[(uPos + 1) % 3])
            {
                return true;
            }
            return false;
        }

        /*
            Function Name : tryFlipEdge
            Parameters : std::vector<vimcube::geometry::Face>& fList, const std::vector<vimcube::geometry::Vertex>& vList, const std::pair<uint32_t, uint32_t>& flipTarget, const vimcube::geometry::Vector3d& normal
            Return Type : bool
            Description : Flip edge of faces with flip target indices
        */
        bool tryFlipEdge(std::vector<vimcube::geometry::Face>& fList, const std::vector<vimcube::geometry::Vertex>& vList, const std::pair<uint32_t, uint32_t>& flipTarget, const vimcube::geometry::Vector3d& normal)
        {
            std::array<vimcube::geometry::Face, 2> matchFaces;
            std::array<uint32_t, 2> unrelatedVidx;
            size_t faceIdx = 0;
            std::array<size_t, 2> faceIdxToEdit;
            size_t i = 0;
            for (const auto& f : fList)
            {
                size_t ok = 0;
                for (const auto& vidx : std::array<uint32_t, 3>{f.v0, f.v1, f.v2})
                {
                    if (vidx == flipTarget.first || vidx == flipTarget.second)
                    {
                        ok++;
                        if (ok == 2)
                        {
                            matchFaces[i] = f;
                            faceIdxToEdit[i] = faceIdx;
                            i++;
                            ok = 0;
                        }
                    }
                }
                faceIdx++;
            }
            if (i < 2) return false;

            size_t j = 0;
            for (const auto& f : matchFaces)
            {
                for (const auto& vidx : std::array<uint32_t, 3>{f.v0, f.v1, f.v2})
                {
                    if (vidx != flipTarget.first && vidx != flipTarget.second)
                    {
                        unrelatedVidx[j] = vidx;
                        j++;
                    }
                }
            }

            // orient test
            float test1 = orient(vList[flipTarget.first].position, vList[flipTarget.second].position, vList[unrelatedVidx[0]].position, normal);
            float test2 = orient(vList[flipTarget.first].position, vList[flipTarget.second].position, vList[unrelatedVidx[1]].position, normal);
            if (test1 * test2 >= 0) return false;

            float test3 = orient(vList[unrelatedVidx[0]].position, vList[unrelatedVidx[1]].position, vList[flipTarget.first].position, normal);
            float test4 = orient(vList[unrelatedVidx[0]].position, vList[unrelatedVidx[1]].position, vList[flipTarget.second].position, normal);
            if (test3 * test4 < 0)
            {
                uint32_t c = std::numeric_limits<uint32_t>::max();
                uint32_t d = std::numeric_limits<uint32_t>::max();

                // check winding direction
                if(checkDirection(matchFaces[0], flipTarget.first, flipTarget.second))
                {
                    c = unrelatedVidx[0];
                    d = unrelatedVidx[1];
                }
                else
                {
                    c = unrelatedVidx[1];
                    d = unrelatedVidx[0];
                }

                fList[faceIdxToEdit[0]] = vimcube::geometry::Face(flipTarget.first, d, c);
                fList[faceIdxToEdit[1]] = vimcube::geometry::Face(d, flipTarget.second, c);
                return true;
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
