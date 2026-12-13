#include "EllipseFitter.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace
{
using Mat3 = std::array<std::array<double, 3>, 3>;

Mat3 multiply3x3(const Mat3& A, const Mat3& B)
{
    Mat3 C = {};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            double sum = 0.0;
            for (int k = 0; k < 3; ++k) {
                sum += A[i][k] * B[k][j];
            }
            C[i][j] = sum;
        }
    }
    return C;
}

std::array<double, 3> multiply3x3Vec(const Mat3& A, const std::array<double, 3>& v)
{
    std::array<double, 3> out = {};
    for (int i = 0; i < 3; ++i) {
        out[i] = A[i][0] * v[0] + A[i][1] * v[1] + A[i][2] * v[2];
    }
    return out;
}

//! Compute approximate orthogonal point-to-ellipse distance via Newton projection
//! onto the ellipse boundary in ellipse-aligned coordinates.
double pointToEllipseDistance(const GeometryUtils::Point2D& p,
                              const GeometryUtils::Ellipse2D& ell)
{
    const double cosPhi = std::cos(ell.angleRad);
    const double sinPhi = std::sin(ell.angleRad);
    const double dx = p.x - ell.center.x;
    const double dy = p.y - ell.center.y;

    // Transform into ellipse-local quadrant (non-negative coordinates by symmetry).
    const double px = std::fabs(dx * cosPhi + dy * sinPhi);
    const double py = std::fabs(-dx * sinPhi + dy * cosPhi);

    const double a = ell.semiMajor;
    const double b = ell.semiMinor;

    double t = std::atan2(a * py, b * px);
    for (int iter = 0; iter < 8; ++iter) {
        const double ct = std::cos(t);
        const double st = std::sin(t);
        const double ex = a * ct;
        const double ey = b * st;
        const double f = (a * a - b * b) * ct * st - px * a * st + py * b * ct;
        const double df = (a * a - b * b) * (ct * ct - st * st) - px * a * ct - py * b * st;
        if (std::fabs(df) < 1e-14) {
            break;
        }
        const double nextT = std::max(0.0, std::min(1.5707963267948966, t - f / df));
        const double step = std::fabs(nextT - t);
        t = nextT;
        if (step < 1e-11 || std::hypot(ex - px, ey - py) < 1e-12) {
            break;
        }
    }

    return std::hypot(a * std::cos(t) - px, b * std::sin(t) - py);
}
} // namespace

EllipseFitResult EllipseFitter::fit(const std::vector<GeometryUtils::Point2D>& points)
{
    EllipseFitResult result;
    const std::vector<GeometryUtils::Point2D> uniquePts =
        GeometryUtils::deduplicatePoints(points, 1e-9);

    if (uniquePts.empty()) {
        result.message = "No points selected. Click grid points first.";
        return result;
    }
    if (uniquePts.size() < 5) {
        result.message = "Insufficient distinct points (need at least 5 for an ellipse).";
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

    double sxx = 0.0;
    double syy = 0.0;
    double sxy = 0.0;
    for (const GeometryUtils::Point2D& p : uniquePts) {
        const double dx = p.x - meanX;
        const double dy = p.y - meanY;
        sxx += dx * dx;
        syy += dy * dy;
        sxy += dx * dy;
    }

    const double trace = sxx + syy;
    const double det2 = sxx * syy - sxy * sxy;
    if (!std::isfinite(trace) || trace <= 1e-12 || det2 <= 1e-7 * trace * trace) {
        result.message = "Points are collinear or degenerate; ellipse is undefined.";
        return result;
    }

    // Center and scale by RMS spread so all design matrix entries are O(1).
    const double scale = std::sqrt(trace / n);
    if (scale <= 1e-12) {
        result.message = "Points are coincident; ellipse is undefined.";
        return result;
    }

    // Build scatter blocks S1 = D1^T D1, S2 = D1^T D2, S3 = D2^T D2
    // where d1 = [u^2, u*v, v^2]^T and d2 = [u, v, 1]^T.
    Mat3 S1 = {};
    Mat3 S2 = {};
    Mat3 S3 = {};

    for (const GeometryUtils::Point2D& p : uniquePts) {
        const double u = (p.x - meanX) / scale;
        const double v = (p.y - meanY) / scale;
        const double d1[3] = { u * u, u * v, v * v };
        const double d2[3] = { u, v, 1.0 };

        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                S1[i][j] += d1[i] * d1[j];
                S2[i][j] += d1[i] * d2[j];
                S3[i][j] += d2[i] * d2[j];
            }
        }
    }

    // Compute T = -S3^{-1} * S2^T column-by-column using partial-pivoting Gaussian elimination.
    std::vector<std::vector<double>> s3Mat(3, std::vector<double>(3, 0.0));
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            s3Mat[i][j] = S3[i][j];
        }
    }

    Mat3 T = {};
    for (int col = 0; col < 3; ++col) {
        std::vector<double> rhs = { -S2[col][0], -S2[col][1], -S2[col][2] };
        std::vector<double> sol;
        if (!GeometryUtils::solveLinearSystem(s3Mat, rhs, sol)) {
            result.message = "Linear scatter block is singular; ellipse is undefined.";
            return result;
        }
        for (int row = 0; row < 3; ++row) {
            T[row][col] = sol[static_cast<std::size_t>(row)];
        }
    }

    // Reduced 3x3 scatter matrix M = S1 + S2 * T = S1 - S2 * S3^{-1} * S2^T.
    const Mat3 S2T = multiply3x3(S2, T);
    Mat3 M = {};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            M[i][j] = S1[i][j] + S2T[i][j];
        }
    }
    M[0][1] = M[1][0] = 0.5 * (M[0][1] + M[1][0]);
    M[0][2] = M[2][0] = 0.5 * (M[0][2] + M[2][0]);
    M[1][2] = M[2][1] = 0.5 * (M[1][2] + M[2][1]);

    // Diagonalize M = V * diag(evalM) * V^T.
    std::array<double, 3> evalM = {};
    Mat3 evecM = {};
    GeometryUtils::jacobiEigenSymmetric3x3(M, evalM, evecM);

    if (evalM[2] <= 1e-14) {
        result.message = "Degenerate point distribution; ellipse is undefined.";
        return result;
    }

    std::array<double, 3> a1 = {};
    bool solvedExact = false;

    // Exact zero-noise conic case: smallest eigenvalue of M is ~0.
    // Accept if its eigenvector satisfies 4*a*c - b^2 > 0 (exact ellipse);
    // otherwise all points lie on an exact non-elliptical conic (hyperbola, parabola, or line pair).
    if (evalM[0] <= 1e-11 * evalM[2]) {
        const std::array<double, 3> v0 = { evecM[0][0], evecM[1][0], evecM[2][0] };
        const double disc0 = 4.0 * v0[0] * v0[2] - v0[1] * v0[1];
        if (disc0 > 1e-10) {
            a1 = v0;
            solvedExact = true;
        } else {
            result.message = "Points lie on a degenerate or non-elliptical conic.";
            return result;
        }
    }

    if (!solvedExact) {
        // Regularize tiny/zero eigenvalues (e.g. exact non-ellipse conic) before forming M^{1/2} and M^{-1/2}.
        const double floorEig = 1e-10 * evalM[2];
        Mat3 V_sqrt = {};
        Mat3 V_invSqrt = {};
        for (int i = 0; i < 3; ++i) {
            for (int k = 0; k < 3; ++k) {
                const double ek = std::max(evalM[k], floorEig);
                V_sqrt[i][k] = evecM[i][k] * std::sqrt(ek);
                V_invSqrt[i][k] = evecM[i][k] / std::sqrt(ek);
            }
        }
        Mat3 evecMT = {};
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                evecMT[i][j] = evecM[j][i];
            }
        }
        const Mat3 Msqrt = multiply3x3(V_sqrt, evecMT);
        const Mat3 MinvSqrt = multiply3x3(V_invSqrt, evecMT);

        // Inverse of ellipse constraint matrix C1:
        // C1 = [0 0 2; 0 -1 0; 2 0 0], C1^{-1} = [0 0 0.5; 0 -1 0; 0.5 0 0].
        const Mat3 C1Inv = { {
            { { 0.0, 0.0, 0.5 } },
            { { 0.0, -1.0, 0.0 } },
            { { 0.5, 0.0, 0.0 } }
        } };

        const Mat3 K = multiply3x3(Msqrt, multiply3x3(C1Inv, Msqrt));
        std::array<double, 3> evalK = {};
        Mat3 evecK = {};
        GeometryUtils::jacobiEigenSymmetric3x3(K, evalK, evecK);

        // Largest positive eigenvalue (evalK[2]) corresponds to 4*a*c - b^2 > 0.
        if (evalK[2] <= 0.0) {
            result.message = "No valid ellipse constraint eigenvector found.";
            return result;
        }
        const std::array<double, 3> wMax = { evecK[0][2], evecK[1][2], evecK[2][2] };
        a1 = multiply3x3Vec(MinvSqrt, wMax);
    }

    const std::array<double, 3> a2 = multiply3x3Vec(T, a1);

    double a = a1[0];
    double b = a1[1];
    double c = a1[2];
    double d = a2[0];
    double e = a2[1];
    double f = a2[2];

    if (a < 0.0) {
        a = -a; b = -b; c = -c; d = -d; e = -e; f = -f;
    }

    const double ellipseDisc = 4.0 * a * c - b * b;
    if (!std::isfinite(ellipseDisc) || ellipseDisc <= 1e-10 || a <= 0.0 || c <= 0.0) {
        result.message = "Points do not form a bounded ellipse.";
        return result;
    }

    const double uc = (b * e - 2.0 * c * d) / ellipseDisc;
    const double vc = (b * d - 2.0 * a * e) / ellipseDisc;
    const double q = -(a * uc * uc + b * uc * vc + c * vc * vc + d * uc + e * vc + f);
    if (!std::isfinite(q) || q <= 1e-12) {
        result.message = "Degenerate ellipse fit (non-positive constant term).";
        return result;
    }

    const double traceQ = a + c;
    const double diffDisc = std::hypot(a - c, b);
    const double lambdaMin = 0.5 * (traceQ - diffDisc);
    const double lambdaMax = 0.5 * (traceQ + diffDisc);
    if (!std::isfinite(lambdaMin) || lambdaMin <= 1e-9 * lambdaMax) {
        result.message = "Fitted conic is nearly parabolic/unbounded.";
        return result;
    }

    const double semiMajorNorm = std::sqrt(q / lambdaMin);
    const double semiMinorNorm = std::sqrt(q / lambdaMax);
    if (!std::isfinite(semiMajorNorm) || !std::isfinite(semiMinorNorm) || semiMajorNorm > 200.0) {
        result.message = "Fitted ellipse axes are unbounded for this point configuration.";
        return result;
    }

    const double angleRad = (diffDisc <= 1e-12 * traceQ)
        ? 0.0
        : 0.5 * std::atan2(-b, c - a);

    GeometryUtils::Ellipse2D ellipse;
    ellipse.center = { meanX + scale * uc, meanY + scale * vc };
    ellipse.semiMajor = scale * semiMajorNorm;
    ellipse.semiMinor = scale * semiMinorNorm;
    ellipse.angleRad = angleRad;
    ellipse.valid = true;

    double sumSqDist = 0.0;
    for (const GeometryUtils::Point2D& p : uniquePts) {
        const double dist = pointToEllipseDistance(p, ellipse);
        sumSqDist += dist * dist;
    }

    result.ellipse = ellipse;
    result.rmsError = std::sqrt(sumSqDist / n);
    result.success = true;
    result.message = "Best-fit ellipse computed.";
    return result;
}
