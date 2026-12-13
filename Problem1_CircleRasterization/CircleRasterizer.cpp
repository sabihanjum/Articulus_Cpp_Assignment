#include "CircleRasterizer.h"
#include <algorithm>
#include <cmath>
#include <limits>

RasterizationResult CircleRasterizer::rasterize(const GridModel& grid,
                                                const GeometryUtils::Circle2D& userCircle)
{
    RasterizationResult result;
    if (!userCircle.valid || !std::isfinite(userCircle.radius) || userCircle.radius <= 1e-6) {
        return result;
    }

    const int rows = grid.rows();
    const int cols = grid.cols();
    const double cx = userCircle.center.x;
    const double cy = userCircle.center.y;
    const double r = userCircle.radius;
    const double rSq = r * r;

    std::vector<bool> marked(static_cast<std::size_t>(grid.pointCount()), false);

    auto markPoint = [&](int row, int col) {
        const int idx = grid.indexOf(row, col);
        if (idx >= 0) {
            marked[static_cast<std::size_t>(idx)] = true;
        }
    };

    // Dual-axis grid-intersection rasterization:
    // 1) Sweep horizontal grid lines y = row within [cy - r, cy + r] and pick
    //    the nearest integer column to each real intersection x*.
    // 2) Sweep vertical grid lines x = col within [cx - r, cx + r] and pick
    //    the nearest integer row to each real intersection y*.
    //
    // Why this generalizes Bresenham/Midpoint to arbitrary real centers & radii:
    // By the triangle inequality, any selected point (col, row) satisfies
    // |distance((col, row), center) - r| <= 0.5 grid units, while producing a
    // connected, single-point-thin boundary without 45-degree gaps.

    const int rowMin = std::max(0, static_cast<int>(std::ceil(cy - r)));
    const int rowMax = std::min(rows - 1, static_cast<int>(std::floor(cy + r)));
    for (int row = rowMin; row <= rowMax; ++row) {
        const double dy = static_cast<double>(row) - cy;
        const double dxSq = std::max(0.0, rSq - dy * dy);
        const double dx = std::sqrt(dxSq);

        const int colRight = static_cast<int>(std::llround(cx + dx));
        const int colLeft = static_cast<int>(std::llround(cx - dx));
        markPoint(row, colRight);
        markPoint(row, colLeft);
    }

    const int colMin = std::max(0, static_cast<int>(std::ceil(cx - r)));
    const int colMax = std::min(cols - 1, static_cast<int>(std::floor(cx + r)));
    for (int col = colMin; col <= colMax; ++col) {
        const double dx = static_cast<double>(col) - cx;
        const double dySq = std::max(0.0, rSq - dx * dx);
        const double dy = std::sqrt(dySq);

        const int rowBottom = static_cast<int>(std::llround(cy + dy));
        const int rowTop = static_cast<int>(std::llround(cy - dy));
        markPoint(rowBottom, col);
        markPoint(rowTop, col);
    }

    double minDist = std::numeric_limits<double>::infinity();
    double maxDist = 0.0;

    for (int idx = 0; idx < grid.pointCount(); ++idx) {
        if (!marked[static_cast<std::size_t>(idx)]) {
            continue;
        }
        result.selectedIndices.push_back(idx);
        const double d = GeometryUtils::distance(grid.logicalPosition(idx), userCircle.center);
        minDist = std::min(minDist, d);
        maxDist = std::max(maxDist, d);
    }

    if (!result.selectedIndices.empty()) {
        result.hasSelection = true;
        result.innerCircle = { userCircle.center, minDist, minDist > 0.0 };
        result.outerCircle = { userCircle.center, maxDist, maxDist > 0.0 };
    }

    return result;
}
