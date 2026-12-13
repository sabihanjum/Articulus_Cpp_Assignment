#include "CoordinateMapper.h"
#include <algorithm>

CoordinateMapper::CoordinateMapper(int rows, int cols)
: _rows(rows > 1 ? rows : 2)
, _cols(cols > 1 ? cols : 2)
, _originX(0.0)
, _originY(0.0)
, _spacing(1.0)
{
}

void CoordinateMapper::updateViewport(unsigned int canvasWidth, unsigned int canvasHeight)
{
    const double widthD = static_cast<double>(canvasWidth);
    const double heightD = static_cast<double>(canvasHeight);
    const double minDim = std::min(widthD, heightD);

    // Reserve an 8% margin on the limiting axis (at least 24 px when possible)
    // so edge points and the status bar have clean visual breathing room.
    const double margin = std::min(minDim * 0.25, std::max(24.0, minDim * 0.08));
    const double usableSpan = std::max(1.0, minDim - 2.0 * margin);
    const int maxSteps = std::max(_rows - 1, _cols - 1);

    _spacing = usableSpan / static_cast<double>(maxSteps);
    _originX = (widthD - static_cast<double>(_cols - 1) * _spacing) * 0.5;
    _originY = (heightD - static_cast<double>(_rows - 1) * _spacing) * 0.5;
}

GeometryUtils::Point2D CoordinateMapper::gridToCanvas(const GeometryUtils::Point2D& gridPos) const
{
    return {
        _originX + gridPos.x * _spacing,
        _originY + gridPos.y * _spacing
    };
}

GeometryUtils::Point2D CoordinateMapper::canvasToGrid(const GeometryUtils::Point2D& canvasPos) const
{
    return {
        (canvasPos.x - _originX) / _spacing,
        (canvasPos.y - _originY) / _spacing
    };
}

double CoordinateMapper::gridDistanceToCanvas(double gridDist) const
{
    return gridDist * _spacing;
}

double CoordinateMapper::canvasDistanceToGrid(double canvasDist) const
{
    return canvasDist / _spacing;
}
