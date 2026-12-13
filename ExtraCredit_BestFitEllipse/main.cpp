#include "MyCanvas.h"

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    MyCanvas* canvas = new MyCanvas();
    canvas->create(600, 600, "Extra Credit - Best-Fit Ellipse");
    glutMainLoop();
    return 0;
}
