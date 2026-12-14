#pragma once
#include "Canvas.h"
#include "CircleRasterizer.h"
#include "Geometry2D.h"
#include <vector>

class MyCanvas : public Canvas {
public:
    MyCanvas();
    ~MyCanvas() override = default;

    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseDrag(int x, int y);

private:
    static constexpr int kGridSize = 20;
    static constexpr float kThickPenWidth = 3.0f;
    static constexpr float kThinPenWidth = 1.0f;

    struct ColorRGB8 {
        GLubyte r;
        GLubyte g;
        GLubyte b;
    };

    static constexpr ColorRGB8 kColorGray{155, 155, 155};
    static constexpr ColorRGB8 kColorBlue{25, 90, 220};
    static constexpr ColorRGB8 kColorRed{220, 35, 35};

    enum class InteractionState {
        Idle,
        Dragging,
        Rasterized
    };

    static void glutMotionCallback(int x, int y);
    void resetGridState();

    geom::CoordinateMapper mapper_;
    InteractionState state_ = InteractionState::Idle;
    geom::Circle userCircle_;
    raster::RasterResult rasterResult_;
    std::vector<bool> highlightedMask_;
};
