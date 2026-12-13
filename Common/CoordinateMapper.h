#ifndef CoordinateMapper_h
#define CoordinateMapper_h

#include "GeometryUtils.h"

//! Maps between logical grid coordinates [0, cols-1] x [0, rows-1] and
//! canvas pixel coordinates [0, width] x [0, height].
//! Uses uniform horizontal/vertical spacing so circles in canvas space
//! remain exact circles (not ellipses) in logical grid space.
class CoordinateMapper
{
public:
    //! Construct a mapper for a grid of the given dimensions.
    CoordinateMapper(int rows = 20, int cols = 20);

    //! Recompute centered origin and uniform grid spacing for the current canvas size.
    void updateViewport(unsigned int canvasWidth, unsigned int canvasHeight);

    //! Convert logical grid coordinates to canvas pixel coordinates.
    GeometryUtils::Point2D gridToCanvas(const GeometryUtils::Point2D& gridPos) const;

    //! Convert canvas pixel coordinates to logical grid coordinates.
    GeometryUtils::Point2D canvasToGrid(const GeometryUtils::Point2D& canvasPos) const;

    //! Convert a distance in logical grid units to canvas pixels.
    double gridDistanceToCanvas(double gridDist) const;

    //! Convert a distance in canvas pixels to logical grid units.
    double canvasDistanceToGrid(double canvasDist) const;

    //! Current uniform spacing between adjacent grid points in canvas pixels.
    double spacing() const { return _spacing; }

    int rows() const { return _rows; }
    int cols() const { return _cols; }

private:
    int _rows;
    int _cols;
    double _originX;
    double _originY;
    double _spacing;
};

#endif // CoordinateMapper_h
