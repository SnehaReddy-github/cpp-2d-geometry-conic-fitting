#include "MyCanvas.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>

MyCanvas::MyCanvas()
    : mapper_(kGridSize, kGridSize, 700, 700),
      selectedMask_(static_cast<size_t>(kGridSize * kGridSize), false) {}

void MyCanvas::clearState() {
    std::fill(selectedMask_.begin(), selectedMask_.end(), false);
    fittedCircle_ = {};
    fittedEllipse_ = {};
    showCircle_ = false;
    showEllipse_ = false;
}

std::vector<geom::Vec2> MyCanvas::collectSelectedGridPoints() const {
    std::vector<geom::Vec2> points;
    for (int row = 0; row < kGridSize; ++row) {
        for (int col = 0; col < kGridSize; ++col) {
            if (selectedMask_[static_cast<size_t>(row * kGridSize + col)]) {
                points.push_back({static_cast<double>(col), static_cast<double>(row)});
            }
        }
    }
    return points;
}

void MyCanvas::onMouseButton(int button, int state, int x, int y) {
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }

    const geom::Vec2 clickPx{static_cast<double>(x), static_cast<double>(y)};
    const geom::Vec2 clickGrid = mapper_.canvasToGrid(clickPx);

    const int nearestCol = static_cast<int>(std::round(clickGrid.x));
    const int nearestRow = static_cast<int>(std::round(clickGrid.y));

    if (nearestCol >= 0 && nearestCol < kGridSize && nearestRow >= 0 && nearestRow < kGridSize) {
        const geom::Vec2 nodePx = mapper_.gridToCanvas({static_cast<double>(nearestCol), static_cast<double>(nearestRow)});
        if ((nodePx - clickPx).length() <= kClickHitRadiusPx) {
            const size_t idx = static_cast<size_t>(nearestRow * kGridSize + nearestCol);
            selectedMask_[idx] = !selectedMask_[idx];
            refresh();
        }
    }
}

void MyCanvas::onKeyboard(unsigned char key, int, int) {
    if (key == 27) {
        std::exit(0);
    }

    const char command = static_cast<char>(std::toupper(static_cast<unsigned char>(key)));
    if (command == 'C') {
        clearState();
        refresh();
    } else if (command == 'G') {
        const auto selectedPoints = collectSelectedGridPoints();
        fittedCircle_ = fitting::ConicFitter::fitBestCircle(selectedPoints);
        showCircle_ = fittedCircle_.isValid;
        showEllipse_ = false;
        refresh();
    } else if (command == 'E') {
        const auto selectedPoints = collectSelectedGridPoints();
        fittedEllipse_ = fitting::ConicFitter::fitBestEllipse(selectedPoints);
        showEllipse_ = fittedEllipse_.isValid;
        showCircle_ = false;
        refresh();
    }
}

void MyCanvas::drawRotatedEllipse(const geom::Ellipse& ellipse) const {
    const double cosTheta = std::cos(ellipse.angleRad);
    const double sinTheta = std::sin(ellipse.angleRad);

    glColor3ub(kColorGreen.r, kColorGreen.g, kColorGreen.b);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < kEllipseSegments; ++i) {
        const double t = (2.0 * geom::kPi * static_cast<double>(i)) / static_cast<double>(kEllipseSegments);
        const double localX = ellipse.semiMajor * std::cos(t);
        const double localY = ellipse.semiMinor * std::sin(t);

        const geom::Vec2 gridPt{
            ellipse.center.x + localX * cosTheta - localY * sinTheta,
            ellipse.center.y + localX * sinTheta + localY * cosTheta
        };
        const geom::Vec2 canvasPt = mapper_.gridToCanvas(gridPt);
        const double glY = static_cast<double>(_height) - canvasPt.y;
        glVertex2f(static_cast<float>(canvasPt.x) + 0.5f, static_cast<float>(glY) + 0.5f);
    }
    glEnd();
}

void MyCanvas::display() {
    mapper_.resize(static_cast<int>(_width), static_cast<int>(_height));
    clear();

    for (int row = 0; row < kGridSize; ++row) {
        for (int col = 0; col < kGridSize; ++col) {
            const geom::Vec2 canvasPos = mapper_.gridToCanvas({static_cast<double>(col), static_cast<double>(row)});
            const bool isSelected = selectedMask_[static_cast<size_t>(row * kGridSize + col)];
            const ColorRGB8 c = isSelected ? kColorBlue : kColorGray;
            drawPoint(static_cast<GLint>(std::round(canvasPos.x)),
                      static_cast<GLint>(std::round(canvasPos.y)),
                      c.r, c.g, c.b);
        }
    }

    if (showCircle_ && fittedCircle_.isValid) {
        const geom::Vec2 centerPx = mapper_.gridToCanvas(fittedCircle_.center);
        glLineWidth(kCurvePenWidth);
        drawCircle(static_cast<GLint>(std::round(centerPx.x)),
                   static_cast<GLint>(std::round(centerPx.y)),
                   static_cast<GLuint>(std::round(mapper_.gridRadiusToCanvas(fittedCircle_.radius))),
                   kColorBlue.r, kColorBlue.g, kColorBlue.b);
    }

    if (showEllipse_ && fittedEllipse_.isValid) {
        glLineWidth(kCurvePenWidth);
        drawRotatedEllipse(fittedEllipse_);
    }

    swapBuffers();
}
