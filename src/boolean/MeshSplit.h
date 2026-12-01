#ifndef MESH_SPLIT_H
#define MESH_SPLIT_H
#include "../geometry/Mesh.h"
#include <vector>
#include <string>

namespace vimcube::boolean
{
    struct MeshSplitResult
    {
        vimcube::geometry::Mesh mesh;
        std::string errorMessage;
    };

    MeshSplitResult computeMeshSplit(const vimcube::geometry::Mesh& m, const std::vector<std::vector<vimcube::geometry::Line3d>>& linesPerFace);
}

#endif
