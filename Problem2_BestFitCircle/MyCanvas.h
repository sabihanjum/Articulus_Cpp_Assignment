#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "CircleFitter.h"
#include "CoordinateMapper.h"
#include "GridModel.h"
#include <string>

//! Interactive canvas for Problem 2 (Best-Fit Circle).
//! Allows toggling grid points between gray and blue via mouse click,
//! pressing 'G' to compute and display the best-fit circle, and pressing 'C'
//! to reset the grid and clear the fitted circle.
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
    void generateBestFitCircle();
    void clearAll();

    GridModel _grid;
    CoordinateMapper _mapper;
    CircleFitResult _fitResult;
    std::string _statusText;
};

#endif // MyCanvas_h
