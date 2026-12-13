#include "MyCanvas.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>

namespace
{
const GLubyte kGrayColor[3] = { 140, 140, 140 };
const GLubyte kBluePointColor[3] = { 0, 90, 235 };
const GLubyte kFittedEllipseColor[3] = { 215, 30, 30 };
const GLubyte kStatusTextColor[3] = { 70, 70, 70 };

const GLfloat kFittedEllipseLineWidth = 2.2f;
const double kClickSelectionThresholdGrid = 0.42;
const double kRadToDeg = 180.0 / 3.14159265358979323846;
} // namespace

MyCanvas::MyCanvas()
: _grid(GridModel::kDefaultRows, GridModel::kDefaultCols)
, _mapper(GridModel::kDefaultRows, GridModel::kDefaultCols)
, _statusText("Click points to toggle | G: Fit Ellipse | C: Clear | ESC: Exit")
{
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::reshape(GLuint width, GLuint height)
{
    Canvas::reshape(width, height);
    _mapper.updateViewport(width, height);
}

void MyCanvas::drawGridPoints()
{
    for (int i = 0; i < _grid.pointCount(); ++i) {
        const GridPoint& pt = _grid.points()[static_cast<std::size_t>(i)];
        const GeometryUtils::Point2D canvasPt = _mapper.gridToCanvas({
            static_cast<double>(pt.col),
            static_cast<double>(pt.row)
        });
        const GLubyte* color = pt.selected ? kBluePointColor : kGrayColor;
        drawPointF(static_cast<GLfloat>(canvasPt.x), static_cast<GLfloat>(canvasPt.y),
                   color[0], color[1], color[2]);
    }
}

void MyCanvas::display()
{
    clear();

    drawGridPoints();

    if (_fitResult.success && _fitResult.ellipse.valid) {
        const GeometryUtils::Point2D canvasCenter = _mapper.gridToCanvas(_fitResult.ellipse.center);
        const double canvasMajor = _mapper.gridDistanceToCanvas(_fitResult.ellipse.semiMajor);
        const double canvasMinor = _mapper.gridDistanceToCanvas(_fitResult.ellipse.semiMinor);
        drawEllipseF(static_cast<GLfloat>(canvasCenter.x),
                     static_cast<GLfloat>(canvasCenter.y),
                     static_cast<GLfloat>(canvasMajor),
                     static_cast<GLfloat>(canvasMinor),
                     static_cast<GLfloat>(_fitResult.ellipse.angleRad),
                     kFittedEllipseColor[0], kFittedEllipseColor[1], kFittedEllipseColor[2],
                     kFittedEllipseLineWidth);
    }

    drawText(12, static_cast<GLint>(_height) - 10, _statusText,
             kStatusTextColor[0], kStatusTextColor[1], kStatusTextColor[2]);

    swapBuffers();
}

void MyCanvas::generateBestFitEllipse()
{
    const std::vector<GeometryUtils::Point2D> selectedPts = _grid.selectedGridPoints();
    _fitResult = EllipseFitter::fit(selectedPts);

    if (_fitResult.success) {
        char buf[180];
        std::snprintf(buf, sizeof(buf),
                      "Ellipse (%zu pts): c=(%.2f,%.2f), a=%.2f, b=%.2f, ang=%.1f deg",
                      selectedPts.size(),
                      _fitResult.ellipse.center.x,
                      _fitResult.ellipse.center.y,
                      _fitResult.ellipse.semiMajor,
                      _fitResult.ellipse.semiMinor,
                      _fitResult.ellipse.angleRad * kRadToDeg);
        _statusText = buf;
        std::cout << "[Extra Credit] " << _statusText
                  << ", RMS=" << _fitResult.rmsError << std::endl;
    } else {
        _statusText = _fitResult.message;
        std::cout << "[Extra Credit] Fit rejected: " << _fitResult.message << std::endl;
    }
}

void MyCanvas::clearAll()
{
    _grid.clearSelection();
    _fitResult = EllipseFitResult();
    _statusText = "Click points to toggle | G: Fit Ellipse | C: Clear | ESC: Exit";
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }

    const GeometryUtils::Point2D gridPos = _mapper.canvasToGrid({
        static_cast<double>(x),
        static_cast<double>(y)
    });
    const int idx = _grid.findNearestPointIndex(gridPos, kClickSelectionThresholdGrid);
    if (idx >= 0) {
        _grid.toggleSelectedByIndex(idx);
        _fitResult = EllipseFitResult();

        char buf[128];
        std::snprintf(buf, sizeof(buf),
                      "Selected %d point(s) | G: Fit Ellipse | C: Clear | ESC: Exit",
                      _grid.selectedCount());
        _statusText = buf;
        refresh();
    }
}

void MyCanvas::onKeyboard(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;

    switch (key) {
    case 'g':
    case 'G':
        generateBestFitEllipse();
        refresh();
        break;
    case 'c':
    case 'C':
        clearAll();
        refresh();
        break;
    case 27: // ESC
        std::exit(0);
        break;
    default:
        break;
    }
}
