#include "MyCanvas.h"

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    auto* app = new MyCanvas(); // Canvas::create transfers ownership into Canvas::_instance
    app->create(700, 700, "Problem 1 - Circle Rasterizer");
    glutMainLoop();
    return 0;
}