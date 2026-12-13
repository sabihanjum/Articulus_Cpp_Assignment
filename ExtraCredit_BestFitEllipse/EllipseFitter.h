#ifndef EllipseFitter_h
#define EllipseFitter_h

#include "GeometryUtils.h"
#include <string>
#include <vector>

//! Result of fitting a best-fit ellipse to a set of 2D points.
struct EllipseFitResult
{
    GeometryUtils::Ellipse2D ellipse;
    double rmsError = 0.0;
    bool success = false;
    std::string message;
};

//! Fits a general rotated 2D ellipse to points using the numerically stable
//! Halir-Flusser (1998) block-eliminated Direct Least-Squares Ellipse Fitting
//! algorithm (minimizing algebraic error subject to the ellipse constraint
//! 4*a*c - b^2 > 0) with centroid and RMS-scale normalization.
class EllipseFitter
{
public:
    //! Fit the best ellipse to the supplied points.
    //! Rejects fewer than 5 distinct points, collinear inputs, and degenerate/unbounded conics.
    static EllipseFitResult fit(const std::vector<GeometryUtils::Point2D>& points);
};

#endif // EllipseFitter_h
