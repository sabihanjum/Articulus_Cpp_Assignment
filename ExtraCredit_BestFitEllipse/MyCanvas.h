#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "CoordinateMapper.h"
#include "EllipseFitter.h"
#include "GridModel.h"
#include <string>

//! Interactive canvas for Extra Credit (Best-Fit Ellipse).
//! Extends Problem 2 to fit and render a general rotated 2D ellipse
//! for the user-selected grid points when 'G' is pressed.
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();

    void reshape(GLuint width, GLuint height) override;
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

private:
    void drawGridPoints();
    void generateBestFitEllipse();
    void clearAll();

    GridModel _grid;
    CoordinateMapper _mapper;
    EllipseFitResult _fitResult;
    std::string _statusText;
};

#endif // MyCanvas_h
