#pragma once

#include <algorithm>
#include <cmath>

namespace geom {

constexpr double kPi = 3.14159265358979323846;
constexpr double kEpsilon = 1e-10;

struct Vec2 {
    double x = 0.0;
    double y = 0.0;

    Vec2 operator+(const Vec2& other) const { return {x + other.x, y + other.y}; }
    Vec2 operator-(const Vec2& other) const { return {x - other.x, y - other.y}; }
    Vec2 operator*(double scalar) const { return {x * scalar, y * scalar}; }

    double lengthSq() const { return x * x + y * y; }
    double length() const { return std::sqrt(lengthSq()); }
};

struct ColorRGB {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
};

struct Circle {
    Vec2 center;
    double radius = 0.0;
    bool isValid = false;
};

struct Ellipse {
    Vec2 center;
    double semiMajor = 0.0;
    double semiMinor = 0.0;
    double angleRad = 0.0;
    bool isValid = false;
};

class CoordinateMapper {
public:
    CoordinateMapper(int gridCols, int gridRows, int canvasWidth, int canvasHeight, double marginRatio = 0.10)
        : cols_(gridCols),
          rows_(gridRows),
          width_(std::max(1, canvasWidth)),
          height_(std::max(1, canvasHeight)),
          marginRatio_(marginRatio) {
        recomputeTransform();
    }

    void resize(int canvasWidth, int canvasHeight) {
        width_ = std::max(1, canvasWidth);
        height_ = std::max(1, canvasHeight);
        recomputeTransform();
    }

    Vec2 gridToCanvas(const Vec2& gridPt) const {
        return {
            originPx_.x + gridPt.x * cellSpacingPx_,
            originPx_.y + gridPt.y * cellSpacingPx_
        };
    }

    Vec2 canvasToGrid(const Vec2& canvasPt) const {
        return {
            (canvasPt.x - originPx_.x) / cellSpacingPx_,
            (canvasPt.y - originPx_.y) / cellSpacingPx_
        };
    }

    double gridRadiusToCanvas(double gridRadius) const {
        return gridRadius * cellSpacingPx_;
    }

    double canvasRadiusToGrid(double canvasRadius) const {
        return canvasRadius / cellSpacingPx_;
    }

    int cols() const { return cols_; }
    int rows() const { return rows_; }

private:
    void recomputeTransform() {
        const double usableW = static_cast<double>(width_) * (1.0 - 2.0 * marginRatio_);
        const double usableH = static_cast<double>(height_) * (1.0 - 2.0 * marginRatio_);

        const double stepX = (cols_ > 1) ? usableW / static_cast<double>(cols_ - 1) : usableW;
        const double stepY = (rows_ > 1) ? usableH / static_cast<double>(rows_ - 1) : usableH;

        cellSpacingPx_ = std::max(1.0, std::min(stepX, stepY));

        const double totalGridW = static_cast<double>(cols_ - 1) * cellSpacingPx_;
        const double totalGridH = static_cast<double>(rows_ - 1) * cellSpacingPx_;

        originPx_.x = 0.5 * (static_cast<double>(width_) - totalGridW);
        originPx_.y = 0.5 * (static_cast<double>(height_) - totalGridH);
    }

    int cols_;
    int rows_;
    int width_;
    int height_;
    double marginRatio_;
    double cellSpacingPx_ = 1.0;
    Vec2 originPx_;
};

} // namespace geom