#pragma once

#include "Geometry2D.h"
#include <vector>

namespace fitting {

class ConicFitter {
public:
    static geom::Circle fitBestCircle(const std::vector<geom::Vec2>& points);
    static geom::Ellipse fitBestEllipse(const std::vector<geom::Vec2>& points);

private:
    static constexpr int kMaxLmIterations = 35;
    static constexpr double kLmConvergenceTol = 1e-9;
};

} // namespace fitting