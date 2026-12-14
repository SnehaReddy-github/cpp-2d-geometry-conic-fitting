#include "CircleRasterizer.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace raster {

RasterResult CircleRasterizer::rasterize(const geom::Circle& targetCircle, int gridCols, int gridRows) {
    RasterResult result;
    if (!targetCircle.isValid || targetCircle.radius <= 1e-6 || gridCols <= 0 || gridRows <= 0) {
        return result;
    }

    std::vector<bool> visited(static_cast<size_t>(gridCols * gridRows), false);

    auto markPointIfInBounds = [&](int col, int row) {
        if (col >= 0 && col < gridCols && row >= 0 && row < gridRows) {
            const size_t flatIndex = static_cast<size_t>(row * gridCols + col);
            if (!visited[flatIndex]) {
                visited[flatIndex] = true;
                result.highlightedPoints.push_back({col, row});
            }
        }
    };

    const double cx = targetCircle.center.x;
    const double cy = targetCircle.center.y;
    const double radius = targetCircle.radius;
    const double radiusSq = radius * radius;

    // Pass 1: Horizontal scanline intersections
    const int minRow = std::max(0, static_cast<int>(std::ceil(cy - radius)));
    const int maxRow = std::min(gridRows - 1, static_cast<int>(std::floor(cy + radius)));
    for (int row = minRow; row <= maxRow; ++row) {
        const double dy = static_cast<double>(row) - cy;
        const double dx = std::sqrt(std::max(0.0, radiusSq - dy * dy));
        markPointIfInBounds(static_cast<int>(std::round(cx - dx)), row);
        markPointIfInBounds(static_cast<int>(std::round(cx + dx)), row);
    }

    // Pass 2: Vertical column intersections
    const int minCol = std::max(0, static_cast<int>(std::ceil(cx - radius)));
    const int maxCol = std::min(gridCols - 1, static_cast<int>(std::floor(cx + radius)));
    for (int col = minCol; col <= maxCol; ++col) {
        const double dx = static_cast<double>(col) - cx;
        const double dy = std::sqrt(std::max(0.0, radiusSq - dx * dx));
        markPointIfInBounds(col, static_cast<int>(std::round(cy - dy)));
        markPointIfInBounds(col, static_cast<int>(std::round(cy + dy)));
    }

    // Pass 3: Inner and outer bounding circles around highlighted points
    if (!result.highlightedPoints.empty()) {
        double minDistance = std::numeric_limits<double>::max();
        double maxDistance = 0.0;

        for (const auto& pt : result.highlightedPoints) {
            const geom::Vec2 gridPos{static_cast<double>(pt.col), static_cast<double>(pt.row)};
            const double dist = (gridPos - targetCircle.center).length();
            minDistance = std::min(minDistance, dist);
            maxDistance = std::max(maxDistance, dist);
        }

        result.innerCircle = {targetCircle.center, minDistance, true};
        result.outerCircle = {targetCircle.center, maxDistance, true};
    }

    return result;
}

} // namespace raster