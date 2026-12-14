#pragma once
#include "Canvas.h"
#include "ConicFitter.h"
#include "Geometry2D.h"
#include <vector>

class MyCanvas : public Canvas {
public:
    MyCanvas();
    ~MyCanvas() override = default;

    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

private:
    static constexpr int kGridSize = 20;
    static constexpr double kClickHitRadiusPx = 12.0;
    static constexpr float kCurvePenWidth = 2.5f;
    static constexpr int kEllipseSegments = 128;

    struct ColorRGB8 {
        GLubyte r;
        GLubyte g;
        GLubyte b;
    };

    static constexpr ColorRGB8 kColorGray{155, 155, 155};
    static constexpr ColorRGB8 kColorBlue{25, 90, 220};
    static constexpr ColorRGB8 kColorGreen{25, 160, 70};

    void clearState();
    void drawRotatedEllipse(const geom::Ellipse& ellipse) const;
    std::vector<geom::Vec2> collectSelectedGridPoints() const;

    geom::CoordinateMapper mapper_;
    std::vector<bool> selectedMask_;
    geom::Circle fittedCircle_;
    geom::Ellipse fittedEllipse_;
    bool showCircle_ = false;
    bool showEllipse_ = false;
};
