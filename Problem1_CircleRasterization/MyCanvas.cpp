#include "MyCanvas.h"
#include <cstdio>
#include <cstdlib>
#include <iostream>

namespace
{
const GLubyte kGrayColor[3] = { 140, 140, 140 };
const GLubyte kBluePointColor[3] = { 0, 90, 235 };
const GLubyte kBlueCircleColor[3] = { 0, 70, 220 };
const GLubyte kRedCircleColor[3] = { 215, 30, 30 };
const GLubyte kStatusTextColor[3] = { 70, 70, 70 };

const GLfloat kPreviewLineWidth = 1.5f;
const GLfloat kOriginalCircleLineWidth = 3.0f;
const GLfloat kBoundCircleLineWidth = 1.0f;
const double kMinDragRadiusGrid = 1e-4;
} // namespace

MyCanvas::MyCanvas()
: _grid(GridModel::kDefaultRows, GridModel::kDefaultCols)
, _mapper(GridModel::kDefaultRows, GridModel::kDefaultCols)
, _isDragging(false)
, _hasFinalResult(false)
, _statusText("Click and drag to draw a circle | C: Reset | ESC: Exit")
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

void MyCanvas::resetState()
{
    _grid.clearSelection();
    _userCircle = GeometryUtils::Circle2D();
    _rasterResult = RasterizationResult();
    _isDragging = false;
    _hasFinalResult = false;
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

void MyCanvas::drawCircleInGridSpace(const GeometryUtils::Circle2D& circle,
                                     GLubyte red, GLubyte green, GLubyte blue,
                                     GLfloat lineWidth)
{
    if (!circle.valid || circle.radius <= 0.0) {
        return;
    }
    const GeometryUtils::Point2D canvasCenter = _mapper.gridToCanvas(circle.center);
    const double canvasRadius = _mapper.gridDistanceToCanvas(circle.radius);
    drawCircleF(static_cast<GLfloat>(canvasCenter.x),
                static_cast<GLfloat>(canvasCenter.y),
                static_cast<GLfloat>(canvasRadius),
                red, green, blue, lineWidth);
}

void MyCanvas::display()
{
    clear();

    drawGridPoints();

    if (_isDragging && _userCircle.valid && _userCircle.radius > kMinDragRadiusGrid) {
        drawCircleInGridSpace(_userCircle,
                              kBlueCircleColor[0], kBlueCircleColor[1], kBlueCircleColor[2],
                              kPreviewLineWidth);
    } else if (_hasFinalResult && _userCircle.valid) {
        drawCircleInGridSpace(_userCircle,
                              kBlueCircleColor[0], kBlueCircleColor[1], kBlueCircleColor[2],
                              kOriginalCircleLineWidth);
        if (_rasterResult.hasSelection) {
            drawCircleInGridSpace(_rasterResult.innerCircle,
                                  kRedCircleColor[0], kRedCircleColor[1], kRedCircleColor[2],
                                  kBoundCircleLineWidth);
            drawCircleInGridSpace(_rasterResult.outerCircle,
                                  kRedCircleColor[0], kRedCircleColor[1], kRedCircleColor[2],
                                  kBoundCircleLineWidth);
        }
    }

    drawText(12, static_cast<GLint>(_height) - 10, _statusText,
             kStatusTextColor[0], kStatusTextColor[1], kStatusTextColor[2]);

    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }

    const GeometryUtils::Point2D gridPos = _mapper.canvasToGrid({
        static_cast<double>(x),
        static_cast<double>(y)
    });

    if (state == GLUT_DOWN) {
        resetState();
        _userCircle.center = gridPos; // Exact floating-point center; never snapped to grid.
        _userCircle.radius = 0.0;
        _userCircle.valid = true;
        _isDragging = true;
        _statusText = "Dragging... release mouse button to rasterize";
    } else if (state == GLUT_UP && _isDragging) {
        _userCircle.radius = GeometryUtils::distance(_userCircle.center, gridPos);
        _isDragging = false;

        if (_userCircle.radius > kMinDragRadiusGrid) {
            _rasterResult = CircleRasterizer::rasterize(_grid, _userCircle);
            for (int idx : _rasterResult.selectedIndices) {
                _grid.setSelectedByIndex(idx, true);
            }
            _hasFinalResult = true;

            char buf[160];
            if (_rasterResult.hasSelection) {
                std::snprintf(buf, sizeof(buf),
                              "Selected %zu pts | r=%.2f | r_in=%.2f | r_out=%.2f",
                              _rasterResult.selectedIndices.size(),
                              _userCircle.radius,
                              _rasterResult.innerCircle.radius,
                              _rasterResult.outerCircle.radius);
            } else {
                std::snprintf(buf, sizeof(buf),
                              "No grid points intersected (r=%.2f) | Click & drag again",
                              _userCircle.radius);
            }
            _statusText = buf;
            std::cout << "[Problem 1] " << _statusText << std::endl;
        } else {
            resetState();
            _statusText = "Click and drag to draw a circle | C: Reset | ESC: Exit";
        }
    }

    refresh();
}

void MyCanvas::onMouseMotion(int x, int y)
{
    if (!_isDragging) {
        return;
    }

    const GeometryUtils::Point2D gridPos = _mapper.canvasToGrid({
        static_cast<double>(x),
        static_cast<double>(y)
    });
    _userCircle.radius = GeometryUtils::distance(_userCircle.center, gridPos);
    refresh();
}

void MyCanvas::onKeyboard(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;

    switch (key) {
    case 'c':
    case 'C':
        resetState();
        _statusText = "Click and drag to draw a circle | C: Reset | ESC: Exit";
        refresh();
        break;
    case 27: // ESC
        std::exit(0);
        break;
    default:
        break;
    }
}
