#include "MeshSplit.h"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <array>
#include "Boolean.h"
#include "GeometryUtils.h"
#include "MeshCleanUp.h"
#include "TriangleSplit.h"

namespace vimcube::boolean
{
    namespace
    {
        /*
            Function Name : assembleMeshFromTriangles
            Parameters : const std::vector<vimcube::geometry::Triangle>& tList
            Return Type : vimcube::geometry::Mesh
            Description : Assemble mesh from triangles
        */
        vimcube::geometry::Mesh assembleMeshFromTriangles(const std::vector<vimcube::geometry::Triangle>& tList)
        {
            std::vector<vimcube::geometry::Vertex> vertices;
            std::vector<vimcube::geometry::Face> faces;

            uint32_t idx = 0;
            for (const auto& t : tList)
            {
                vertices.push_back(vimcube::geometry::Vertex(t.p0));
                vertices.push_back(vimcube::geometry::Vertex(t.p1));
                vertices.push_back(vimcube::geometry::Vertex(t.p2));

                faces.push_back(vimcube::geometry::Face(idx, idx + 1, idx + 2));
                idx += 3;
            }
            vimcube::geometry::Mesh result(faces, vertices, std::vector<vimcube::geometry::Edge>());
            result.setEdgesByFaces();
            
            return removeDegenerateTriangles(weldVertices(result).mesh).mesh;
        }
    }

    /*
        Function Name : computeMeshSplit
        Parameters : const vimcube::geometry::Mesh& m, const std::vector<std::vector<vimcube::geometry::Line3d>>& linesPerFace
        Return Type : MeshSplitResult
        Description : Split a mesh by calling triangle split method
    */
    MeshSplitResult computeMeshSplit(const vimcube::geometry::Mesh& m, const std::vector<std::vector<vimcube::geometry::Line3d>>& linesPerFace)
    {
        MeshSplitResult result;
        if (m.getFaces().size() != linesPerFace.size())
        {
            result.errorMessage = "number of faces is not same as number of lines";
            return result;
        }

        std::vector<vimcube::geometry::Vertex> vertices = m.getVertices();
        for (const auto& lines : linesPerFace)
        {
            for (const auto& l : lines)
            {
                vertices.push_back(l.start);
                vertices.push_back(l.end);
            }
        }
        WeldResult w = weldVertices(vimcube::geometry::Mesh(vertices, std::vector<vimcube::geometry::Edge>()));

        auto newLinesPerFace = linesPerFace;
        size_t idx = m.getVertices().size();
        for (auto& lines : newLinesPerFace)
        {
            for (auto& l : lines)
            {
                l.start = w.mesh.getVertices()[w.remap[idx]].position;
                idx++;

                l.end = w.mesh.getVertices()[w.remap[idx]].position;
                idx++;
            }
        }

        std::vector<vimcube::geometry::Triangle> tList;
        for (const auto& f : m.getFaces())
        {
            tList.push_back(getTriangleFromFace(m, f));
        }

        auto extra = newLinesPerFace;
        std::vector<vimcube::geometry::Triangle> tListSorted;
        size_t i = 0;
        for (const auto& t : tList)
        {
            for (const auto& l : newLinesPerFace[i])
            {
                for (auto& p : std::array<vimcube::geometry::Point3d, 2>{l.start, l.end})
                {
                    std::optional<uint32_t> snappedIdx = snapPointToTriangleEdge(p, t);
                    if (snappedIdx == std::nullopt)
                    {
                        continue;
                    }

                    std::array<uint32_t, 3> idsI = {m.getFaces()[i].v0, m.getFaces()[i].v1, m.getFaces()[i].v2};
                    uint32_t u = idsI[*snappedIdx];
                    uint32_t v = idsI[(*snappedIdx + 1) % 3];

                    for (size_t j = 0; j < m.getFaces().size(); j++)
                    {
                        if (i == j) continue;
                        std::array<uint32_t, 3> idsJ = {m.getFaces()[j].v0, m.getFaces()[j].v1, m.getFaces()[j].v2};
                        for (size_t k = 0; k < 3; k++)
                        {
                            if (idsJ[k] == u && idsJ[(k + 1) % 3] == v)
                            {
                                extra[j].push_back(vimcube::geometry::Line3d(p, p));
                            }
                            else if (idsJ[k] == v && idsJ[(k + 1) % 3] == u)
                            {
                                extra[j].push_back(vimcube::geometry::Line3d(p, p));
                            }
                        }
                    }
                }
            }
            i++;
        }

        i = 0;
        for (const auto& t : tList)
        {
            uint32_t num = extra[i].size();
            if (num == 0)
            {
                tListSorted.push_back(t);
            }
            else
            {
                TriangleSplitResult r = computeTriangleSplit(t, extra[i]);
                if (!r.errorMessage.empty())
                {
                    result.errorMessage = r.errorMessage;
                    return result;
                }
                tListSorted.insert(tListSorted.end(), r.tList.begin(), r.tList.end());
            }
            i++;
        }
        vimcube::geometry::Mesh assembledMesh = assembleMeshFromTriangles(tListSorted);
        if (!checkIsMeshClosed(assembledMesh).isClosed && checkIsMeshClosed(m).isClosed)
        {
            result.errorMessage = "Input mesh is closed, but output mesh is not closed";
            return result;
        }
        result.mesh = std::move(assembledMesh);
        return result;
    }
}
