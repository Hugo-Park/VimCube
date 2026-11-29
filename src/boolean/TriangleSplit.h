#ifndef TRIANGLE_SPLIT_H
#define TRIANGLE_SPLIT_H
#include "../geometry/GeoTypes.h"
#include <vector>
#include <string>

namespace vimcube::boolean
{
    struct TriangleSplitResult
    {
        std::vector<vimcube::geometry::Triangle> tList;
        std::string errorMessage;
    };

    TriangleSplitResult computeTriangleSplit(const vimcube::geometry::Triangle& t, const vimcube::geometry::Line3d& l);
}

#endif
