#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "CircleRasterizer.h"
#include "CoordinateMapper.h"
#include "GridModel.h"
#include <string>

//! Interactive canvas for Problem 1 (Circle Rasterization).
//! Allows clicking and dragging anywhere in canvas space to define a circle,
//! highlights the nearest grid points in blue on release, and renders the
//! original user circle (thick blue) along with inner and outer circles (thin red).
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();

    void reshape(GLuint width, GLuint height) override;
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;

private:
    void resetState();
    void drawGridPoints();
    void drawCircleInGridSpace(const GeometryUtils::Circle2D& circle,
                               GLubyte red, GLubyte green, GLubyte blue,
                               GLfloat lineWidth);

    GridModel _grid;
    CoordinateMapper _mapper;
    GeometryUtils::Circle2D _userCircle;
    RasterizationResult _rasterResult;
    bool _isDragging;
    bool _hasFinalResult;
    std::string _statusText;
};

#endif // MyCanvas_h
