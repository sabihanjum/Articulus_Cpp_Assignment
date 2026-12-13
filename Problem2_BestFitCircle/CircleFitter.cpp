#include "CircleFitter.h"
#include <algorithm>
#include <cmath>

namespace
{
double computeGeometricCost(const std::vector<GeometryUtils::Point2D>& pts,
                            double cx, double cy, double r)
{
    double sumSq = 0.0;
    for (const GeometryUtils::Point2D& p : pts) {
        const double d = std::hypot(p.x - cx, p.y - cy);
        const double err = d - r;
        sumSq += err * err;
    }
    return 0.5 * sumSq;
}
} // namespace

CircleFitResult CircleFitter::fit(const std::vector<GeometryUtils::Point2D>& points)
{
    CircleFitResult result;
    const std::vector<GeometryUtils::Point2D> uniquePts =
        GeometryUtils::deduplicatePoints(points, 1e-9);

    if (uniquePts.empty()) {
        result.message = "No points selected. Click grid points first.";
        return result;
    }
    if (uniquePts.size() < 3) {
        result.message = "Insufficient distinct points (need at least 3).";
        return result;
    }

    const double n = static_cast<double>(uniquePts.size());
    double meanX = 0.0;
    double meanY = 0.0;
    for (const GeometryUtils::Point2D& p : uniquePts) {
        meanX += p.x;
        meanY += p.y;
    }
    meanX /= n;
    meanY /= n;

    // Accumulate centroid-centered moments for algebraic least squares.
    double suu = 0.0;
    double svv = 0.0;
    double suv = 0.0;
    double suuu = 0.0;
    double svvv = 0.0;
    double suvv = 0.0;
    double suuv = 0.0;

    for (const GeometryUtils::Point2D& p : uniquePts) {
        const double u = p.x - meanX;
        const double v = p.y - meanY;
        const double uu = u * u;
        const double vv = v * v;
        suu += uu;
        svv += vv;
        suv += u * v;
        suuu += uu * u;
        svvv += vv * v;
        suvv += u * vv;
        suuv += uu * v;
    }

    // Check spread and collinearity via eigenvalues/determinant of 2x2 scatter matrix.
    const double trace = suu + svv;
    const double det = suu * svv - suv * suv;
    if (!std::isfinite(trace) || trace <= 1e-12 || det <= 1e-8 * trace * trace) {
        result.message = "Points are collinear or degenerate; circle is undefined.";
        return result;
    }

    // Solve 2x2 centered normal equations using partial-pivoting Gaussian elimination:
    // [suu  suv] [uc] = 0.5 * [suuu + suvv]
    // [suv  svv] [vc]         [svvv + suuv]
    std::vector<std::vector<double>> normalMat = {
        { suu, suv },
        { suv, svv }
    };
    std::vector<double> normalRhs = {
        0.5 * (suuu + suvv),
        0.5 * (svvv + suuv)
    };
    std::vector<double> centerOffset;
    if (!GeometryUtils::solveLinearSystem(normalMat, normalRhs, centerOffset)) {
        result.message = "Failed to solve linear system for circle fit.";
        return result;
    }

    const double uc = centerOffset[0];
    const double vc = centerOffset[1];
    const double rSq = uc * uc + vc * vc + trace / n;
    if (!std::isfinite(rSq) || rSq <= 1e-12) {
        result.message = "Degenerate circle fit (non-positive radius squared).";
        return result;
    }

    double cx = meanX + uc;
    double cy = meanY + vc;
    double r = std::sqrt(rSq);

    // Refine algebraic initialization using Levenberg-Marquardt to minimize true
    // orthogonal Euclidean distance error sum((d_i - r)^2) when n > 3.
    double cost = computeGeometricCost(uniquePts, cx, cy, r);
    if (uniquePts.size() > 3) {
        double lambda = 1e-3;
        for (int iter = 0; iter < 30; ++iter) {
            std::vector<std::vector<double>> H(3, std::vector<double>(3, 0.0));
            std::vector<double> g(3, 0.0);

            for (const GeometryUtils::Point2D& p : uniquePts) {
                const double dx = p.x - cx;
                const double dy = p.y - cy;
                const double d = std::hypot(dx, dy);
                if (d <= 1e-12) {
                    continue;
                }
                const double err = d - r;
                const double j0 = -dx / d;
                const double j1 = -dy / d;
                const double j2 = -1.0;

                H[0][0] += j0 * j0; H[0][1] += j0 * j1; H[0][2] += j0 * j2;
                H[1][1] += j1 * j1; H[1][2] += j1 * j2;
                H[2][2] += j2 * j2;

                g[0] -= j0 * err;
                g[1] -= j1 * err;
                g[2] -= j2 * err;
            }
            H[1][0] = H[0][1];
            H[2][0] = H[0][2];
            H[2][1] = H[1][2];

            for (int k = 0; k < 3; ++k) {
                H[k][k] += lambda * std::max(H[k][k], 1e-6);
            }

            std::vector<double> delta;
            if (!GeometryUtils::solveLinearSystem(H, g, delta)) {
                lambda *= 10.0;
                continue;
            }

            const double nextCx = cx + delta[0];
            const double nextCy = cy + delta[1];
            const double nextR = r + delta[2];
            if (!std::isfinite(nextCx) || !std::isfinite(nextCy) || !std::isfinite(nextR) || nextR <= 1e-6) {
                lambda *= 10.0;
                continue;
            }

            const double nextCost = computeGeometricCost(uniquePts, nextCx, nextCy, nextR);
            if (nextCost < cost) {
                const double stepNorm = std::sqrt(delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]);
                cx = nextCx;
                cy = nextCy;
                r = nextR;
                cost = nextCost;
                lambda = std::max(lambda * 0.3, 1e-9);
                if (stepNorm < 1e-10) {
                    break;
                }
            } else {
                lambda *= 5.0;
                if (lambda > 1e8) {
                    break;
                }
            }
        }
    }

    if (!std::isfinite(cx) || !std::isfinite(cy) || !std::isfinite(r) || r <= 0.0 || r > 1e6) {
        result.message = "Numerical instability encountered during circle fitting.";
        return result;
    }

    result.circle = { { cx, cy }, r, true };
    result.rmsError = std::sqrt((2.0 * cost) / n);
    result.success = true;
    result.message = "Best-fit circle computed.";
    return result;
}
