#include "MyCanvas.h"

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    auto* app = new MyCanvas();
    app->create(700, 700, "Problem 2 - Best-Fit Circle (G) & Ellipse (E)");
    glutMainLoop();
    return 0;
}