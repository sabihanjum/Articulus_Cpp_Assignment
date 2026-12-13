#ifndef CircleFitter_h
#define CircleFitter_h

#include "GeometryUtils.h"
#include <string>
#include <vector>

//! Result of fitting a best-fit circle to a set of 2D points.
struct CircleFitResult
{
    GeometryUtils::Circle2D circle;
    double rmsError = 0.0;
    bool success = false;
    std::string message;
};

//! Fits a circle to 2D points using centroid-normalized algebraic least squares
//! (Kasa initialization) followed by Levenberg-Marquardt geometric distance
//! refinement minimizing sum((distance(p_i, center) - radius)^2).
class CircleFitter
{
public:
    //! Fit the best circle to the supplied points.
    //! Rejects fewer than 3 distinct points, coincident points, and collinear/degenerate inputs.
    static CircleFitResult fit(const std::vector<GeometryUtils::Point2D>& points);
};

#endif // CircleFitter_h
