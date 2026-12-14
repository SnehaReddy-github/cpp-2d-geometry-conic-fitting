#pragma once

#include "Geometry2D.h"
#include <vector>

namespace raster {

struct GridCoord {
    int col = 0;
    int row = 0;
};

struct RasterResult {
    std::vector<GridCoord> highlightedPoints;
    geom::Circle innerCircle;
    geom::Circle outerCircle;
};

class CircleRasterizer {
public:
    static RasterResult rasterize(const geom::Circle& targetCircle, int gridCols, int gridRows);
};

} // namespace raster