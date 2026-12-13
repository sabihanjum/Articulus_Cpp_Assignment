#ifndef CircleRasterizer_h
#define CircleRasterizer_h

#include "GeometryUtils.h"
#include "GridModel.h"
#include <vector>

//! Result of rasterizing a continuous circle onto a discrete 2D grid.
struct RasterizationResult
{
    std::vector<int> selectedIndices;
    GeometryUtils::Circle2D innerCircle;
    GeometryUtils::Circle2D outerCircle;
    bool hasSelection = false;
};

//! Rasterizes an arbitrary continuous circle (floating-point center and radius
//! in logical grid space) onto a discrete GridModel using a dual-axis
//! grid-intersection nearest-neighbor criterion.
class CircleRasterizer
{
public:
    //! Identify the grid points that best represent userCircle and compute
    //! the tightest concentric inner and outer bounding circles enclosing them.
    //! \param grid        Target logical grid.
    //! \param userCircle  User-defined circle in logical grid coordinates.
    //! \return Selected grid point indices and concentric inner/outer circles.
    static RasterizationResult rasterize(const GridModel& grid,
                                         const GeometryUtils::Circle2D& userCircle);
};

#endif // CircleRasterizer_h
