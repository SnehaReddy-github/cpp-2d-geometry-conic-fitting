#include "MyCanvas.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

MyCanvas::MyCanvas()
    : mapper_(kGridSize, kGridSize, 700, 700),
      highlightedMask_(static_cast<size_t>(kGridSize * kGridSize), false) {}

void MyCanvas::glutMotionCallback(int x, int y) {
    static_cast<MyCanvas&>(Canvas::GetInstance()).onMouseDrag(x, y);
}

void MyCanvas::resetGridState() {
    std::fill(highlightedMask_.begin(), highlightedMask_.end(), false);
    rasterResult_ = {};
    userCircle_ = {};
}

void MyCanvas::onKeyboard(unsigned char key, int, int) {
    if (key == 27) { // ESC exits cleanly
        std::exit(0);
    }
}

void MyCanvas::onMouseButton(int button, int state, int x, int y) {
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }

    if (state == GLUT_DOWN) {
        glutMotionFunc(MyCanvas::glutMotionCallback);
        resetGridState();
        state_ = InteractionState::Dragging;
        userCircle_.center = mapper_.canvasToGrid({static_cast<double>(x), static_cast<double>(y)});
        userCircle_.radius = 0.0;
        userCircle_.isValid = true;
        refresh();
    } else if (state == GLUT_UP && state_ == InteractionState::Dragging) {
        const geom::Vec2 releaseGrid = mapper_.canvasToGrid({static_cast<double>(x), static_cast<double>(y)});
        userCircle_.radius = (releaseGrid - userCircle_.center).length();

        rasterResult_ = raster::CircleRasterizer::rasterize(userCircle_, kGridSize, kGridSize);
        for (const auto& coord : rasterResult_.highlightedPoints) {
            highlightedMask_[static_cast<size_t>(coord.row * kGridSize + coord.col)] = true;
        }

        state_ = InteractionState::Rasterized;
        refresh();
    }
}

void MyCanvas::onMouseDrag(int x, int y) {
    if (state_ != InteractionState::Dragging) {
        return;
    }
    const geom::Vec2 cursorGrid = mapper_.canvasToGrid({static_cast<double>(x), static_cast<double>(y)});
    userCircle_.radius = (cursorGrid - userCircle_.center).length();
    refresh();
}

void MyCanvas::display() {
    mapper_.resize(static_cast<int>(_width), static_cast<int>(_height));
    clear();

    // 1. Draw 20x20 grid points
    for (int row = 0; row < kGridSize; ++row) {
        for (int col = 0; col < kGridSize; ++col) {
            const geom::Vec2 canvasPos = mapper_.gridToCanvas({static_cast<double>(col), static_cast<double>(row)});
            const bool isBlue = highlightedMask_[static_cast<size_t>(row * kGridSize + col)];
            const ColorRGB8 c = isBlue ? kColorBlue : kColorGray;
            drawPoint(static_cast<GLint>(std::round(canvasPos.x)),
                      static_cast<GLint>(std::round(canvasPos.y)),
                      c.r, c.g, c.b);
        }
    }

    // 2. Draw active drag circle or final rasterized circles
    if (state_ == InteractionState::Dragging && userCircle_.isValid) {
        const geom::Vec2 centerPx = mapper_.gridToCanvas(userCircle_.center);
        const GLuint radiusPx = static_cast<GLuint>(std::round(mapper_.gridRadiusToCanvas(userCircle_.radius)));
        glLineWidth(kThickPenWidth);
        drawCircle(static_cast<GLint>(std::round(centerPx.x)),
                   static_cast<GLint>(std::round(centerPx.y)),
                   radiusPx,
                   kColorBlue.r, kColorBlue.g, kColorBlue.b);
    } else if (state_ == InteractionState::Rasterized && userCircle_.isValid) {
        const geom::Vec2 centerPx = mapper_.gridToCanvas(userCircle_.center);

        // Original user circle in thick blue
        glLineWidth(kThickPenWidth);
        drawCircle(static_cast<GLint>(std::round(centerPx.x)),
                   static_cast<GLint>(std::round(centerPx.y)),
                   static_cast<GLuint>(std::round(mapper_.gridRadiusToCanvas(userCircle_.radius))),
                   kColorBlue.r, kColorBlue.g, kColorBlue.b);

        // Inner and outer bounding circles in thin red
        glLineWidth(kThinPenWidth);
        if (rasterResult_.innerCircle.isValid) {
            drawCircle(static_cast<GLint>(std::round(centerPx.x)),
                       static_cast<GLint>(std::round(centerPx.y)),
                       static_cast<GLuint>(std::round(mapper_.gridRadiusToCanvas(rasterResult_.innerCircle.radius))),
                       kColorRed.r, kColorRed.g, kColorRed.b);
        }
        if (rasterResult_.outerCircle.isValid) {
            drawCircle(static_cast<GLint>(std::round(centerPx.x)),
                       static_cast<GLint>(std::round(centerPx.y)),
                       static_cast<GLuint>(std::round(mapper_.gridRadiusToCanvas(rasterResult_.outerCircle.radius))),
                       kColorRed.r, kColorRed.g, kColorRed.b);
        }
    }

    swapBuffers();
}